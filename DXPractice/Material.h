#pragma once
#include <DirectXMath.h>

struct MaterialData
{
	DirectX::XMFLOAT3 color = {1.f, 1.f, 1.f};
	float specularIntensity;
	float specularPower;
	float rimIntensity = 0.f;

	DirectX::XMFLOAT2 padding;
};
