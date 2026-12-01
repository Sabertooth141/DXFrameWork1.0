#include "HitSparkComponent.h"

#include "GameContext.h"
#include "GameObject.h"
#include "TextRenderer.h"

void HitSparkComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	particleSystem = &context.particleSys;
	textRenderer = &context.textRenderer;
}

void HitSparkComponent::OnHitDealt(const HitEvent& event)
{
	if (!particleSystem)
	{
		return;
	}

	particleSystem->SpawnBurst(sparks, event.contactPoint, event.normal, event.swingDir);

#ifndef NDEBUG
	if (textRenderer)
	{
		const bool hasSwing = event.swingDir.x != 0.f || event.swingDir.y != 0.f || event.swingDir.z != 0.f;
		textRenderer->Log("[Spark] %s -> %s %s%s", owner->GetName().c_str(), event.victim->GetName().c_str(),
			event.hurtboxName.c_str(), hasSwing ? "" : " (no swing)");
	}
#endif
}
