cbuffer LightCBuf : register(b0)
{
	float3 lightPos;
	float lightType; // 0 point, 1 directional (= lightType* in Light.h)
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
	float3 lightDir; // directional: the way the light travels
	float padding5;
	float3 rimColor;
	float rimPower;
}

cbuffer MatCBuf : register(b1)
{
	float3 matColor;
	float specularIntensity;
	float specularPower;
	float rimIntensity; // 0 = no rim
	float2 padding3;
}

#include "FrameData.hlsli"

Texture2D tex : register(t0);
SamplerState sampler0 : register(s0);

static const float lightTypeDirectional = 1.f;

float4 main(
	float3 worldPos : POSITION,
	float3 normal : NORMAL,
	float2 texcoord : TEXCOORD,
	bool isFrontFace : SV_IsFrontFace
) : SV_TARGET
{
	normal = normalize(isFrontFace ? normal : -normal);

	float3 dirToL;
	float att;
	if (lightType >= lightTypeDirectional - 0.5f)
	{
		dirToL = -lightDir;
		att = 1.f;
	}
	else
	{
		float3 vToL = lightPos - worldPos;
		float dist = length(vToL);
		dirToL = vToL / dist;
		att = 1 / (attConst + attLin * dist + attQuad * (dist * dist));
	}

	// diffuse
	float nDotL = dot(normal, dirToL);
	float halfLambert = nDotL * 0.5f + 0.5f;
	halfLambert *= halfLambert;
	float3 diffuse = diffuseColor * diffuseIntensity * att * halfLambert;

	// specular: only where the surface really faces the light (diffuse wraps, highlights must not)
	float3 refl = reflect(-dirToL, normal);
	float3 toEye = normalize(camPos - worldPos);
	float3 specular = att * diffuseColor * pow(max(0, dot(refl, toEye)), specularPower) * specularIntensity * step(0.f, nDotL);

	// rim
	float rimBase = 1.f - saturate(dot(normal, toEye));
	float3 rim = rimColor * pow(rimBase, rimPower) * rimIntensity;

	// texture real albedo or 1x1 white
	float4 texSample = tex.Sample(sampler0, texcoord);
	clip(texSample.a - 0.3f);
	float3 texColor = texSample.rgb;

	float3 result = saturate((diffuse + ambient) * texColor * matColor + specular + rim);

	// distance fog: same formula and values as the floor, so objects and floor fade together (no seam at the base)
	float fogAmount = smoothstep(fogStart, fogEnd, distance(camPos, worldPos));
	result = lerp(result, fogColor, fogAmount);

	return float4(result, 1);
}
