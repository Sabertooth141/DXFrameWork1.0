#include "CameraShakeEmitter.h"

#include "ActionController.h"
#include "SkeletalAnimatorComponent.h"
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
	animator = owner->GetComponent<SkeletalAnimatorComponent>();
}

void CameraShakeEmitter::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	if (!animator)
	{
		return;
	}

	for (const FiredAnimationEvent& event : animator->GetFiredEvents())
	{
		if (event.type != FiredEventType::MARKER || event.eventName != CameraShakeEvents::shake)
		{
			continue;
		}

		CameraShakeLevel level = CameraShakeLevel::LIGHT;
		if (!TryParseCameraShakeLevel(event.param, level))
		{
#ifndef NDEBUG
			textRenderer->Log("[Shake] %s %s @%.2f: '%s' is not a shake level (light / medium / heavy)",
				owner->GetName().c_str(), event.clipName.c_str(), event.timeSec, event.param.c_str());
#endif
			continue;
		}

#ifndef NDEBUG
		textRenderer->Log("[Shake] %s marker %s @%.2f: %s", owner->GetName().c_str(), event.clipName.c_str(),
			event.timeSec, CameraShakeLevelName(level));
#endif

		// player no effect | dragon scales over distance
		cameraShake->AddShake(level, owner->GetTransform()->GetPosition());
	}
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
