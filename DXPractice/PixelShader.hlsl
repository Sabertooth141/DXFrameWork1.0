cbuffer LightCBuf : register(b0)
{
	float3 lightPos;
	float padding0;
	float3 ambient;
	float padding1;
	float3 diffuseColor;
	float diffuseIntensity;
	float attConst;
	float attLin;
	float attQuad;
	float padding2;
	float3 camPos;
	float padding4;
}

cbuffer MatCBuf : register(b1)
{
	float3 matColor;
	float specularIntensity;
	float specularPower;
	float3 padding3;
}

// per frame, filled by RenderSystem (FrameData.h): same layout as in GridFloorPixelShader.hlsl
cbuffer FrameCBuf : register(b4)
{
	float time;
	float fogStart;
	float fogEnd;
	float framePadding0;
	float3 fogColor;
	float framePadding1;
	float2 eventRingCenterXZ;
	float eventRingStartTime;
	float framePadding2;
}

Texture2D tex : register(t0);
SamplerState sampler0 : register(s0);

float4 main(
	float3 worldPos : POSITION,
	float3 normal : NORMAL,
	float2 texcoord : TEXCOORD,
	bool isFrontFace : SV_IsFrontFace
) : SV_TARGET
{
	normal = normalize(isFrontFace ? normal : -normal );

	float3 vToL = lightPos - worldPos;
	float dist = length(vToL);
	float3 dirToL = vToL / dist;
	float att = 1 / (attConst + attLin * dist + attQuad * (dist * dist));

	// diffuse
	float3 diffuse = diffuseColor * diffuseIntensity * att * max(0, dot(dirToL, normal));

	// specular
	float3 refl = reflect(-dirToL, normal);
	float3 toEye = normalize(camPos - worldPos); // highlight
	float3 specular = att * diffuseColor * pow(max(0, dot(refl, toEye)), specularPower) * specularIntensity;

	// texture real albedo or 1x1 white
	float4 texSample = tex.Sample(sampler0, texcoord);
	clip(texSample.a - 0.3f);
	float3 texColor = texSample.rgb;

	float3 result = saturate((diffuse + ambient) * texColor * matColor + specular);

	// distance fog: same formula and values as the floor, so objects and floor fade together (no seam at the base)
	float fogAmount = smoothstep(fogStart, fogEnd, distance(camPos, worldPos));
	result = lerp(result, fogColor, fogAmount);

	return float4(result, 1);
}
