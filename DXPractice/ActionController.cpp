#include "ActionController.h"

#include <algorithm>
#include <string>
#include <vector>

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

	if (!animator->PlayClip(action.clip, (std::max)(fadeSec, minFadeSec), startSec, action.playbackSpeed))
	{
		return false;
	}

	currAction = &action;

	// starting partway in skips every marker before startSec: put back the invuln state they would have left
	if (startSec > 0.f)
	{
		RestoreInvulnAt(startSec);
	}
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

void ActionController::RestoreInvulnAt(float timeSec)
{
	if (!hitVolume || !currAction)
	{
		return;
	}

	const std::vector<AnimationEvent>* events = animator->GetClipEvents(currAction->clip);
	if (!events)
	{
		return;
	}

	// only the invuln state is replayed: hitboxes / sfx / floor marks before the start stay skipped
	bool isOn = false;
	for (const AnimationEvent& event : *events)
	{
		if (event.timeSec >= timeSec)
		{
			break; // sorted by time; a marker exactly at timeSec still fires normally on the first frame
		}

		if (event.eventName == invulnOnEvent)
		{
			isOn = true;
		}
		else if (event.eventName == invulnOffEvent)
		{
			isOn = false;
		}
	}

	if (isOn)
	{
		hitVolume->SetAllHurtboxEnabled(false);
		isInvuln = true; // Stop() turns them back on, same as a fired InvulnOn
	}
}