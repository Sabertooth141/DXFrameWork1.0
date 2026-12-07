#include "ActionController.h"

#include "ActionData.h"
#include "GameObject.h"
#include "HitVolumeComponent.h"
#include "SkeletalAnimatorComponent.h"

namespace 
{
	constexpr auto comboWindowEvent = "ComboWindow";
	constexpr auto comboWindowEndEvent = "ComboWindowEnd";
	constexpr auto comboWindowCanMove = "CanMove";
	constexpr auto comboWindowCanRoll = "CanRoll";
	constexpr auto invulnOnEvent = "InvulnOn";
	constexpr auto invulnOffEvent = "InvulnOff";
}

void ActionController::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	hitVolume = owner->GetComponent<HitVolumeComponent>();
}

void ActionController::Tick()
{
	didCancelOpenThisFrame = false;

	if (!currAction)
	{
		return;
	}

	if (hitVolume)
	{
		if (animator->WasMarkerFired(invulnOnEvent))
		{
			hitVolume->SetAllHurtboxEnabled(false);
			isInvuln = true;
		}
		if (animator->WasMarkerFired(invulnOffEvent))
		{
			hitVolume->SetAllHurtboxEnabled(true);
			isInvuln = false;
		}
	}

	std::string comboWndParam;
	if (!isCancelOpen && animator->WasMarkerFired(comboWindowEvent, comboWndParam))
	{
		if (comboWndParam == comboWindowCanMove)
		{
			canMoveCancel = true;
		}
		isCancelOpen = true;
		isComboOpen = true;
		didCancelOpenThisFrame = true;
	}
	
	comboWndParam = "";
	if (animator->WasMarkerFired(comboWindowEndEvent, comboWndParam))
	{
		if (comboWndParam == comboWindowCanMove)
		{
			canMoveCancel = true;
		}

		if (comboWndParam == comboWindowCanRoll)
		{
			canRollCancel = true;
		}

		isComboOpen = false;
	}
}

bool ActionController::Play(const ActionDef& action, float minFadeSec, float startSec)
{
	Stop();

	if (!animator)
	{
		return false;
	}

	float fadeSec;
	if (action.fadeInSec < 0.f)
	{
		fadeSec = animator->ResolveFadeSec(action.clip);
	}
	else
	{
		fadeSec = action.fadeInSec;
	}

	if (!animator->PlayClip(action.clip, std::max(fadeSec, minFadeSec), startSec, action.playbackSpeed))
	{
		return false;
	}

	currAction = &action;
	return true;
}

void ActionController::Stop()
{
	if (isInvuln && hitVolume)
	{
		hitVolume->SetAllHurtboxEnabled(true);
	}

	currAction = nullptr;
	isComboOpen = false;
	isCancelOpen = false;
	canMoveCancel = false;
	canRollCancel = false;
	didCancelOpenThisFrame = false;
	isInvuln = false;
}

float ActionController::GetRootMotionScale() const
{
	if (currAction)
	{
		return currAction->rootMotionScale;
	}
	else
	{
		return 1.f;
	}
}

bool ActionController::IsFinished() const
{
	return currAction && animator->IsFinished();
}
