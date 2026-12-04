// VFX: soft round shapes from uv. uv = 0 (capsules, ground shapes) stays solid
struct VSOut
{
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    float4 params : TEXCOORD1; // x seed, y age01, z erosion, w floorFadeHeight (used from P2)
    float3 worldPos : TEXCOORD2;
    float4 pos : SV_POSITION;
};

float4 main(VSOut input) : SV_TARGET
{
	// 1 in the centre, 0 at r = 1 and beyond (quad corners), no rim
    float r2 = dot(input.uv, input.uv);
    float shape = saturate(1.f - r2);
    shape *= shape;

    float4 color = input.color;
    color.a *= shape;
    return color;
}