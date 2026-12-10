#include "HitVfxComponent.h"

#include "ActionController.h"
#include "ActionData.h"
#include "GameContext.h"
#include "GameObject.h"
#include "HitVfxPresets.h"
#include "TextRenderer.h"

void HitVfxComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	particleSystem = &context.particleSys;
	textRenderer = &context.textRenderer;
	cam3D = &context.cam3D;
}

void HitVfxComponent::OnHitDealt(const HitEvent& event)
{
	if (!particleSystem || !cam3D)
	{
		return;
	}

	// the attack that landed decides the size. Looked up per hit: hits are rare, and no Start-order dependency
	const ActionController* actions = owner->GetComponent<ActionController>();
	const ActionDef* action = actions ? actions->GetCurrAction() : nullptr;
	const HitVfxLevel level = action ? action->hitVfx : fallbackLevel;

	// no swing (hitbox's first frame / barely moving): the slash runs along the screen's right
	DirectX::XMFLOAT3 fallbackSwing;
	DirectX::XMStoreFloat3(&fallbackSwing, cam3D->GetCamRight());

	const bool hasSwing = SpawnHitVfx(*particleSystem, GetHitVfxPreset(level), event.contactPoint, event.normal,
		event.swingDir, fallbackSwing);

#ifndef NDEBUG
	if (textRenderer)
	{
		textRenderer->Log("[HitVfx] %s -> %s %s: %s %s%s", owner->GetName().c_str(), event.victim->GetName().c_str(),
			event.hurtboxName.c_str(), action ? action->name : "-", HitVfxLevelName(level),
			hasSwing ? "" : " (no swing)");
	}
#endif
}
