#include "HitstopComponent.h"

#include "GameContext.h"
#include "GameObject.h"
#include "ActionController.h"
#include "ActionData.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"

void HitstopComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	actionController = owner->GetComponent<ActionController>();
	textRenderer = &context.textRenderer;
}

void HitstopComponent::OnHitDealt(const HitEvent& event)
{
	const ActionDef* action = actionController ? actionController->GetCurrAction() : nullptr;
	const float durationSec = action ? action->hitstopSec : defaultSec;

	assert(durationSec <= maxDurationSec && "ActionDef hitstopSec is above HitstopComponent::maxDurationSec");

#ifndef NDEBUG
	lastActionName = action ? action->name : "-";
	lastTriggerSec = durationSec;

	if (textRenderer)
	{
		textRenderer->Log("[Hitstop] %s %s -> %s: %.2f s%s", owner->GetName().c_str(), action ? action->name : "-",
		                  event.victim->GetName().c_str(), durationSec, isEnabled ? "" : " (OFF)");
	}
#endif

	Trigger(durationSec);
}

void HitstopComponent::Trigger(float durationSec)
{
	assert(durationSec >= 0.f && "negative hitstop duration");

	if (!isEnabled)
	{
		return;
	}

	remainingSec = std::max(remainingSec, std::min(durationSec, maxDurationSec));
}

void HitstopComponent::Cancel()
{
	remainingSec = 0.f;
}

float HitstopComponent::Tick(float deltaTime)
{
	controllerScale = animScale;

	if (!isEnabled)
	{
		remainingSec = 0.f;
	}

	if (remainingSec > 0.f)
	{
		const float frozenSec = std::min(remainingSec, deltaTime);
		remainingSec -= frozenSec;

		if (deltaTime > 0.f)
		{
			animScale = (deltaTime - frozenSec) / deltaTime;
		}
		else
		{
			animScale = 0.f;
		}
	}
	else
	{
		animScale = 1.f;
	}

	if (animator)
	{
		animator->SetHitstopScale(animScale);
	}

	return controllerScale;
}
