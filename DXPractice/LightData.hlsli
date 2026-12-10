#ifndef LIGHT_DATA_HLSLI
#define LIGHT_DATA_HLSLI

static const float lightTypeDirectional = 1.f; // = lightType* in Light.h (0 = point)

// = LightData in Light.h, filled every frame by RenderSystem (active LightComponent + camera position)
cbuffer LightCBuf : register(b0)
{
	float3 lightPos; // point
	float lightType; // 0 point, 1 directional
	float3 ambient;
	float lightPadding0;
	float3 diffuseColor;
	float diffuseIntensity;
	float attConst; // point
	float attLin;
	float attQuad;
	float lightPadding1;
	float3 camPos;
	float lightPadding2;
	float3 lightDir; // directional: the way the light travels
	float lightPadding3;
	float3 rimColor;
	float rimPower; // higher = thinner
}

// direction from the surface to the light + distance falloff (directional: -lightDir, no falloff)
float3 DirToLight(float3 worldPos, out float att)
{
	if (lightType >= lightTypeDirectional - 0.5f)
	{
		att = 1.f;
		return -lightDir;
	}

	float3 vToL = lightPos - worldPos;
	float dist = length(vToL);
	att = 1.f / (attConst + attLin * dist + attQuad * (dist * dist));
	return vToL / dist;
}

// diffuse wrap shared by meshes and lit VFX: half-Lambert squared (the shadow side gets darker, never black)
float HalfLambertSq(float3 normal, float3 dirToL)
{
	float halfLambert = dot(normal, dirToL) * 0.5f + 0.5f;
	return halfLambert * halfLambert;
}

#endif