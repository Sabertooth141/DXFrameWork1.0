// VFX: soft round shapes from uv. uv = 0 (capsules, ground shapes) stays solid
struct VSOut
{
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
	float4 params : TEXCOORD1; // x seed, y age01, z erosion, w floorFadeHeight
	float3 worldPos : TEXCOORD2;
	nointerpolation float4 style : TEXCOORD3; // x shade mode, y blade phase / atlas cell, z billboard rotation
	nointerpolation float3 quadRight : TEXCOORD4; // world direction of uv +x
	nointerpolation float3 quadUp : TEXCOORD5; // world direction of uv +y
	nointerpolation float3 toCamera : TEXCOORD6; // quad normal
	float4 pos : SV_POSITION;
};

#include "LightData.hlsli"
#include "FrameData.hlsli"

// = vfxAtlases in VfxAtlas.h: same order as the t registers, grids = columns x rows
Texture2D flameAtlas : register(t0);
Texture2D slashAtlas : register(t1);
Texture2D dustAtlas : register(t2);
SamplerState atlasSampler : register(s0);

static const float2 flameGrid = float2(4.f, 4.f);
static const float2 slashGrid = float2(2.f, 8.f);
static const float2 dustGrid = float2(4.f, 4.f);

static const float noiseCellsAcross = 2.5f; // noise cells per uv unit: the quad (2 units wide) holds 5
static const float erosionSharpness = 8.f; // ~2 = cloudy holes, ~8 = crisp flame tongues

// shade modes = vfxShade* in VfxAtlas.h (sent as float, rounded here)
static const uint shadeBlade = 1u;
static const uint shadeFlameAtlas = 2u;
static const uint shadeSlashAtlas = 3u;
static const uint shadeDustAtlas = 4u;
static const float scanlinesPerBlade = 34.f; // stripes over the full a -> b length

static const float3 lumaWeights = float3(0.299f, 0.587f, 0.114f); // perceived brightness of an rgb colour
static const float coverageGlow = 0.f; // 0 = glow (additive), 1 = solid (dust)
static const float coverageSolid = 1.f;
static const float dustFlatness = 0.35f; // 0 = full ball, 1 = flat card facing the camera (shading only)

// slash: density above coreStart turns toward white (full white from coreEnd): white-hot line, coloured edge
static const float slashCoreStart = 0.35f;
static const float slashCoreEnd = 0.8f;

// integer hash -> 0..1 (same mixing as GridFloorPixelShader's Hash, two inputs + salt)
float Hash2(int2 cell, uint salt)
{
	uint h = asuint(cell.x) * 747796405u + asuint(cell.y) * 2891336453u + salt * 1442695041u;
	h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
	h = (h >> 22u) ^ h;
	return float(h) / 4294967295.f;
}

// value noise: a random value on every grid corner, smoothly blended inside the cell
float ValueNoise(float2 p, uint salt)
{
	float2 cellFloor = floor(p);
	float2 f = p - cellFloor;
	float2 w = f * f * (3.f - 2.f * f); // smoothstep weight: zero slope at the cell edges, no creases

	int2 cell = int2(cellFloor);
	float v00 = Hash2(cell, salt);
	float v10 = Hash2(cell + int2(1, 0), salt);
	float v01 = Hash2(cell + int2(0, 1), salt);
	float v11 = Hash2(cell + int2(1, 1), salt);
	return lerp(lerp(v00, v10, w.x), lerp(v01, v11, w.x), w.y);
}

float4 BladeShade(VSOut input)
{
	float v = abs(input.uv.y); // 0 center, 1 edge / blade spine
	float core = 1.f - smoothstep(0.f, 0.5f, v);
	float body = 1.f - smoothstep(0.25f, 1.f, v);
	float rim = smoothstep(0.78f, 0.98f, v);

	// scanline
	float scan = 0.7f + 0.3f * step(0.5f, frac(input.uv.x * scanlinesPerBlade - input.style.y));

	float3 rgb = core * 0.85f + input.color.rgb * (body * 0.6f + rim * 1.3f);
	return float4(rgb, input.color.a * scan);
}

// 0..1 inside one cell: x along uv.x (streaks: tail -> head), y down (texture rows run top to bottom)
float2 InCellUV(VSOut input)
{
	return float2(input.uv.x, -input.uv.y) * 0.5f + 0.5f;
}

// shape 0..1 from one atlas cell = brightness x alpha (the look on black; an opaque sheet has alpha 1).
// the cell offset is constant per triangle, so the sheet uv's slopes are the in-cell slopes / grid
float AtlasDensity(Texture2D atlas, float2 inCell, float2 inCellDdx, float2 inCellDdy, uint cell, float2 grid)
{
	uint columns = uint(grid.x);
	float2 cellPos = float2(cell % columns, cell / columns);
	float2 sheetUV = (cellPos + inCell) / grid;
	float4 texel = atlas.SampleGrad(atlasSampler, sheetUV, inCellDdx / grid, inCellDdy / grid);
	return dot(texel.rgb, lumaWeights) * texel.a;
}

float ErosionMask(VSOut input)
{
	uint salt = uint(input.params.x * 65535.f); // own pattern per particle
	float2 noisePos = input.uv * noiseCellsAcross;
	float noise = ValueNoise(noisePos, salt) * 0.65f + ValueNoise(noisePos * 2.03f, salt + 1u) * 0.35f;
	float threshold = input.params.y * input.params.z;
	return saturate((noise - threshold) * erosionSharpness + 1.f);
}

// lit dust: albedo (layer colour) lit like a mesh (ambient + wrapped diffuse, LightData.hlsli), then the scene fog.
// N = a ball's normal from the in-quad uv, put into world space with the quad's own axes (built in the vertex shader)
float3 DustLit(VSOut input)
{
	float2 p = input.uv; // -1..1: +x = quad right, +y = quad up
	float bulge = sqrt(saturate(1.f - dot(p, p))); // 1 in the centre (faces the camera), 0 at the rim
	float3 ballNormal = float3(p, bulge);
	float3 localNormal = lerp(ballNormal, float3(0.f, 0.f, 1.f), dustFlatness);
	float3 normal = normalize(localNormal.x * input.quadRight + localNormal.y * input.quadUp + localNormal.z * input.toCamera);

	float att;
	float3 dirToL = DirToLight(input.worldPos, att);
	float3 lighting = ambient + diffuseColor * diffuseIntensity * att * HalfLambertSq(normal, dirToL);
	float3 lit = saturate(input.color.rgb * lighting);

	// distance fog: same formula as PixelShader / the floor, so dust fades with the scene
	float fogAmount = smoothstep(fogStart, fogEnd, distance(camPos, input.worldPos));
	return lerp(lit, fogColor, fogAmount);
}

float4 Premultiply(float3 rgb, float alpha, float coverage)
{
	return float4(rgb * alpha, alpha * coverage);
}

float4 main(VSOut input) : SV_TARGET
{
	// soft floor: fade out over the last fadeHeight metres above y = 0 (0 = off). Shared by every look
	float fadeHeight = input.params.w;
	float floorFade = fadeHeight > 0.f ? saturate(input.worldPos.y / fadeHeight) : 1.f;

	uint shadeMode = uint(input.style.x + 0.5f);
	uint cell = uint(input.style.y + 0.5f);

	// in-cell uv and its screen-space slopes BEFORE any branch: the GPU gets the slopes (for the mip level) from
	// neighbouring pixels, which is only defined outside branches. AtlasDensity reuses them
	float2 inCell = InCellUV(input);
	float2 inCellDdx = ddx(inCell);
	float2 inCellDdy = ddy(inCell);

	// every look only fills a straight colour + alpha here; Premultiply below is the single exit
	float3 rgb;
	float alpha;
	float coverage = coverageGlow;
	if (shadeMode == shadeBlade)
	{
		float4 blade = BladeShade(input);
		rgb = blade.rgb;
		alpha = blade.a;
	}
	else
	{
		// tint: a texture gives only the shape, the particle's colour gradient gives the colour
		rgb = input.color.rgb;
		float shape;
		if (shadeMode == shadeFlameAtlas)
		{
			shape = AtlasDensity(flameAtlas, inCell, inCellDdx, inCellDdy, cell, flameGrid);
		}
		else if (shadeMode == shadeSlashAtlas)
		{
			shape = AtlasDensity(slashAtlas, inCell, inCellDdx, inCellDdy, cell, slashGrid);
			rgb = lerp(input.color.rgb, float3(1.f, 1.f, 1.f), smoothstep(slashCoreStart, slashCoreEnd, shape));
		}
		else if (shadeMode == shadeDustAtlas)
		{
			shape = AtlasDensity(dustAtlas, inCell, inCellDdx, inCellDdy, cell, dustGrid);
			rgb = DustLit(input);
			coverage = coverageSolid;
		}
		else
		{
			// 1 in the centre, 0 at r = 1 and beyond: round blob on a quad, tapered needle on a streak
			float r2 = dot(input.uv, input.uv);
			shape = saturate(1.f - r2);
			shape *= shape;
		}

		alpha = input.color.a * shape * ErosionMask(input);
	}

	alpha *= floorFade;

	if (coverage > 0.f)
	{
		alpha = saturate(alpha);
	}

	return Premultiply(rgb, alpha, coverage);
}
