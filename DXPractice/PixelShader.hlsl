cbuffer MatCBuf : register(b1)
{
	float3 matColor;
	float specularIntensity;
	float specularPower;
	float rimIntensity; // 0 = no rim
	float2 padding3;
}

#include "FrameData.hlsli"
#include "LightData.hlsli"

Texture2D tex : register(t0);
SamplerState sampler0 : register(s0);

float4 main(
	float3 worldPos : POSITION,
	float3 normal : NORMAL,
	float2 texcoord : TEXCOORD,
	bool isFrontFace : SV_IsFrontFace
) : SV_TARGET
{
	normal = normalize(isFrontFace ? normal : -normal);

	float att;
	float3 dirToL = DirToLight(worldPos, att);

	// diffuse
	float nDotL = dot(normal, dirToL);
	float3 diffuse = diffuseColor * diffuseIntensity * att * HalfLambertSq(normal, dirToL);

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
