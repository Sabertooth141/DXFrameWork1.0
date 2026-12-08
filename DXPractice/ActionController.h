#pragma once
#include "IComponent.h"

class HitVolumeComponent;
class SkeletalAnimatorComponent;
struct ActionDef;

class ActionController : public IComponent
{
public:
	void OnAttach(GameContext& context) override;

	void Tick();
	// ends curr clip - if clip missing / nothing active = false.
	// startSec > 0: markers before it are skipped, but the invuln state they leave is restored
	bool Play(const ActionDef& action, float minFadeSec = 0.f, float startSec = 0.f);
	// end or interrupt
	void Stop();

	const ActionDef* GetCurrAction() const
	{
		return currAction;
	}

	bool IsActive() const
	{
		return currAction != nullptr;
	}

	float GetRootMotionScale() const;

	bool IsFinished() const;

	bool IsComboOpen() const
	{
		return isComboOpen;
	}

	bool IsCancelOpen() const
	{
		return isCancelOpen;
	}

	bool CanMoveCancel() const
	{
		return canMoveCancel;
	}

	bool CanRollCancel() const
	{
		return canRollCancel;
	}

	bool DidCancelOpenThisFrame() const
	{
		return didCancelOpenThisFrame;
	}

private:
	void RestoreInvulnAt(float timeSec);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	HitVolumeComponent* hitVolume = nullptr;
	const ActionDef* currAction = nullptr;

	bool isComboOpen = false;
	bool isCancelOpen = false;
	bool canMoveCancel = false;
	bool canRollCancel = false;
	bool didCancelOpenThisFrame = false;
	bool isInvuln = false;
};
