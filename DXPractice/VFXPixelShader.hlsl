// VFX: soft round shapes from uv. uv = 0 (capsules, ground shapes) stays solid
struct VSOut
{
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    float4 params : TEXCOORD1; // x seed, y age01, z erosion, w floorFadeHeight (used from P2)
    float3 worldPos : TEXCOORD2;
    float4 pos : SV_POSITION;
};

static const float noiseCellsAcross = 2.5f; // noise cells per uv unit: the quad (2 units wide) holds 5
static const float erosionSharpness = 8.f; // ~2 = cloudy holes, ~8 = crisp flame tongues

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

float4 main(VSOut input) : SV_TARGET
{
	// 1 in the centre, 0 at r = 1 and beyond (quad corners), no rim
    float r2 = dot(input.uv, input.uv);
    float shape = saturate(1.f - r2);
    shape *= shape;

	// erosion: holes open where the noise is below a threshold that rises with age.
	// +1: erosion 0 keeps the mask >= 1 (solid) without a branch
    uint salt = uint(input.params.x * 65535.f); // own pattern per particle
    float2 noisePos = input.uv * noiseCellsAcross;
    float noise = ValueNoise(noisePos, salt) * 0.65f + ValueNoise(noisePos * 2.03f, salt + 1u) * 0.35f;
    float threshold = input.params.y * input.params.z;
    float erosionMask = saturate((noise - threshold) * erosionSharpness + 1.f);

	// soft floor: fade out over the last fadeHeight metres above y = 0 (0 = off)
    float fadeHeight = input.params.w;
    float floorFade = fadeHeight > 0.f ? saturate(input.worldPos.y / fadeHeight) : 1.f;

    float4 color = input.color;
    color.a *= shape * erosionMask * floorFade;
    return color;
}