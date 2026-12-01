#pragma once
#include "IComponent.h"
#include "ParticleSystem.h"

class TextRenderer;

class HitSparkComponent : public IComponent
{
public:
	void OnAttach(GameContext& context) override;
	void OnHitDealt(const HitEvent& event) override;

public:
	BurstDesc sparks;

private:
	ParticleSystem* particleSystem = nullptr;
	TextRenderer* textRenderer = nullptr;
};

