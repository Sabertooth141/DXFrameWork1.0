#pragma once
#include <DirectXMath.h>

#include "IComponent.h"
struct LightData;

enum class LightType : uint8_t
{
	POINT,
	DIRECTIONAL
};

class LightComponent : public IComponent
{
public:
	LightData ToLightData() const;

	void OnAttach(GameContext& context) override;

public:
	bool isEnabled = true;
	LightType type = LightType::POINT;
	DirectX::XMFLOAT3 color = {1.f, 1.f, 1.f};
	float intensity = 2.f;
	DirectX::XMFLOAT3 ambient{ 0.5f, 0.5f, 0.5f };
	DirectX::XMFLOAT3 rimColor{ 0.35f, 0.9f, 1.f };
	float rimPower = 3.f;

	// point only
	float attConst = 1.f;
	float attLin = 0.045f;
	float attQuad = 0.0075f;
};

