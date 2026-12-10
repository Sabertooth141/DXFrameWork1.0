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
	float4 style : TEXCOORD2;
};

// same struct in VfxPixelShader.hlsl: the signatures must match
struct VSOut
{
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
	float4 params : TEXCOORD1;
	float3 worldPos : TEXCOORD2;
	nointerpolation float4 style : TEXCOORD3; // x shade mode, y blade phase / atlas cell, z billboard rotation
	nointerpolation float3 quadRight : TEXCOORD4; // world direction of uv +x (billboards: camera right turned by style.z)
	nointerpolation float3 quadUp : TEXCOORD5; // world direction of uv +y
	nointerpolation float3 toCamera : TEXCOORD6; // quad normal = -camera forward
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

	// camera axes = the view matrix's first three columns (XMMatrixLookToLH). Includes camera shake, the billboards
	// do not: a fraction of a degree off while shaking, invisible in the lighting
	float3 camRight = float3(view._11, view._21, view._31);
	float3 camUp = float3(view._12, view._22, view._32);
	float3 camForward = float3(view._13, view._23, view._33);

	// same turn as VfxRenderer::DrawBillboard: uv x / y stay glued to the rotated texture
	float cosAngle = cos(input.style.z);
	float sinAngle = sin(input.style.z);
	output.quadRight = camRight * cosAngle + camUp * sinAngle;
	output.quadUp = camUp * cosAngle - camRight * sinAngle;
	output.toCamera = -camForward;
	return output;
}