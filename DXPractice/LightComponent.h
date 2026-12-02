#pragma once
#include <DirectXMath.h>

#include "IComponent.h"
struct LightData;

class LightComponent : public IComponent
{
public:
	LightData ToLightData() const;

	void OnAttach(GameContext& context) override;

public:
	bool isEnabled = true;
	DirectX::XMFLOAT3 color = {1.f, 1.f, 1.f};
	float intensity = 2.f;
	DirectX::XMFLOAT3 ambient{ 0.5f, 0.5f, 0.5f };

	float attConst = 1.f;
	float attLin = 0.045f;
	float attQuad = 0.0075f;
};

