#include "CameraShakeEmitter.h"

#include "ActionController.h"
#include "ActionData.h"
#include "CameraShake.h"
#include "GameContext.h"
#include "GameObject.h"
#include "TextRenderer.h"

void CameraShakeEmitter::Awake()
{
	MonoBehavior::Awake();

	cameraShake = &owner->GetContext().cameraShake;
}

void CameraShakeEmitter::Start()
{
	MonoBehavior::Start();

	actionController = owner->GetComponent<ActionController>();
}

void CameraShakeEmitter::OnHitDealt(const HitEvent& event)
{
	if (!isShakingOnHitDealt)
	{
		return;
	}

	ShakeForAction(actionController ? actionController->GetCurrAction() : nullptr, "hitDealt");
}

void CameraShakeEmitter::OnHitTaken(const HitEvent& event)
{
	if (!isShakingOnHitTaken)
	{
		return;
	}

	// attacker move decides intensity
	const ActionController* attackerActions = event.attacker ? event.attacker->GetComponent<ActionController>() : nullptr;
	ShakeForAction(attackerActions ? attackerActions->GetCurrAction() : nullptr, "hitTaken");
}

void CameraShakeEmitter::ShakeForAction(const ActionDef* action, const char* source) const
{
	const CameraShakeLevel level = action ? action->hitShake : fallBackShakeLevel;

#ifndef NDEBUG
	textRenderer->Log("[Shake] %s %s %s: %s", owner->GetName().c_str(), source, action ? action->name : "-",
		CameraShakeLevelName(level));
#endif

	cameraShake->AddShake(level);
}
