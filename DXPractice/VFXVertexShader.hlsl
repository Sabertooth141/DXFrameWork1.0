// VFX: CPU-built world-space triangles (model = identity). Layout = VfxVertex in VfxRenderer.h
cbuffer VfxTransformCBuf : register(b0)
{
	matrix world;
	matrix view;
	matrix projection;
}

struct VSIn
{
	float3 pos : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
	float4 params : TEXCOORD1;
	float2 style : TEXCOORD2;
};

// same struct in VfxPixelShader.hlsl: the signatures must match
struct VSOut
{
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
	float4 params : TEXCOORD1;
	float3 worldPos : TEXCOORD2;
	nointerpolation float2 style : TEXCOORD3; // pass style param on to pixelshader
	float4 pos : SV_POSITION;
};

VSOut main(VSIn input)
{
	VSOut output;
	float4 worldPos = mul(float4(input.pos, 1.f), world);
	output.worldPos = worldPos.xyz;
	output.pos = mul(mul(worldPos, view), projection);
	output.color = input.color;
	output.uv = input.uv;
    output.style = input.style;
	output.params = input.params;
	return output;
}
