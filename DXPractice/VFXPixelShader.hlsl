// VFX: soft round shapes from uv. uv = 0 (capsules, ground shapes) stays solid
struct VSOut
{
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
	float4 params : TEXCOORD1; // x seed, y age01, z erosion, w floorFadeHeight (used from P2)
	float3 worldPos : TEXCOORD2;
	nointerpolation float2 style : TEXCOORD3; // x shade mode, y blade scanline phase / atlas cell
	float4 pos : SV_POSITION;
};

Texture2D flameAtlas : register(t0);
SamplerState atlasSampler : register(s0);

static const float noiseCellsAcross = 2.5f; // noise cells per uv unit: the quad (2 units wide) holds 5
static const float erosionSharpness = 8.f; // ~2 = cloudy holes, ~8 = crisp flame tongues

// shade modes = vfxShade* in VfxRenderer.h (sent as float, rounded here)
static const uint shadeBlade = 1u;
static const uint shadeAtlas = 2u;
static const float scanlinesPerBlade = 34.f; // stripes over the full a -> b length

static const uint atlasCellsAcross = 4u; // = vfxAtlasCellsAcross in VfxRenderer.h
static const float3 lumaWeights = float3(0.299f, 0.587f, 0.114f); // perceived brightness of an rgb colour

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

float2 AtlasUV(VSOut input)
{
	uint cell = uint(input.style.y + 0.5f);
	float2 cellPos = float2(cell % atlasCellsAcross, cell / atlasCellsAcross);
	float2 inCell = float2(input.uv.x, -input.uv.y) * 0.5f + 0.5f;
	return (cellPos + inCell) / float(atlasCellsAcross);
}

float ErosionMask(VSOut input)
{
	uint salt = uint(input.params.x * 65535.f); // own pattern per particle
	float2 noisePos = input.uv * noiseCellsAcross;
	float noise = ValueNoise(noisePos, salt) * 0.65f + ValueNoise(noisePos * 2.03f, salt + 1u) * 0.35f;
	float threshold = input.params.y * input.params.z;
	return saturate((noise - threshold) * erosionSharpness + 1.f);
}

float4 main(VSOut input) : SV_TARGET
{
	// soft floor: fade out over the last fadeHeight metres above y = 0 (0 = off). Shared by every look
	float fadeHeight = input.params.w;
	float floorFade = fadeHeight > 0.f ? saturate(input.worldPos.y / fadeHeight) : 1.f;

	uint shadeMode = uint(input.style.x + 0.5f);

	// atlas uv and its screen-space slopes BEFORE any branch: the GPU gets the slopes (for the mip level) from
	// neighbouring pixels, which is only defined outside branches. SampleGrad below reuses them
	float2 atlasUV = AtlasUV(input);
	float2 atlasDdx = ddx(atlasUV);
	float2 atlasDdy = ddy(atlasUV);

	if (shadeMode == shadeBlade)
	{
		float4 blade = BladeShade(input);
		blade.a *= floorFade;
		return blade;
	}

	float shape;
	if (shadeMode == shadeAtlas)
	{
		// tint: the texture gives only brightness, the particle's colour gradient gives the colour
		float3 texel = flameAtlas.SampleGrad(atlasSampler, atlasUV, atlasDdx, atlasDdy).rgb;
		shape = dot(texel, lumaWeights);
	}
	else
	{
		// 1 in the centre, 0 at r = 1 and beyond (quad corners), no rim
		float r2 = dot(input.uv, input.uv);
		shape = saturate(1.f - r2);
		shape *= shape;
	}

	float4 color = input.color;
	color.a *= shape * ErosionMask(input) * floorFade;
	return color;
}
