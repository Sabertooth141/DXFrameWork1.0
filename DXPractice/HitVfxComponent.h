#pragma once
#include "HitVfxLevel.h"
#include "IComponent.h"
#include "ParticleSystem.h"

class Camera3D;
class TextRenderer;

class HitVfxComponent : public IComponent
{
public:
	void OnAttach(GameContext& context) override;
	void OnHitDealt(const HitEvent& event) override;

public:
	HitVfxLevel fallbackLevel = HitVfxLevel::LIGHT;

private:
	ParticleSystem* particleSystem = nullptr;
	TextRenderer* textRenderer = nullptr;
	const Camera3D* cam3D = nullptr;
};

