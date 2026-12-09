#pragma once
#include <DirectXMath.h>

// light types, same values in PixelShader.hlsl
inline constexpr float lightTypePoint = 0.f;
inline constexpr float lightTypeDirectional = 1.f;

struct LightData
{
	DirectX::XMFLOAT3 lightPos; // point
	float lightType = lightTypePoint;

	DirectX::XMFLOAT3 ambient;
	float padding1;

	DirectX::XMFLOAT3 diffuseColor;
	float diffuseIntensity;

	float attConst; // point
	float attLin;
	float attQuad;
	float padding2;

	DirectX::XMFLOAT3 camPos;	// for specualr highlight
	float padding3;

	DirectX::XMFLOAT3 lightDir; // dir light
	float padding5;

	DirectX::XMFLOAT3 rimColor; // rim light
	float rimPower; // higher = thinner
};
