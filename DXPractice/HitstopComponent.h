#pragma once
#include "IComponent.h"

class TextRenderer;
class ActionController;
class SkeletalAnimatorComponent;

class HitstopComponent : public IComponent
{
public:
	void OnAttach(GameContext& context) override;
	void OnHitDealt(const HitEvent& event) override;

	void Trigger(float durationSec);

	void Cancel();

	float Tick(float deltaTime);

	bool IsFrozen() const
	{
		return remainingSec > 0.f;
	}

	float GetRemainingSec() const
	{
		return remainingSec;
	}

	float GetAnimScale() const
	{
		return animScale;
	}

	float GetControllerScale() const
	{
		return controllerScale;
	}

#ifndef NDEBUG
	const char* GetLastActionName() const
	{
		return lastActionName;
	}

	float GetLastTriggerSec() const
	{
		return lastTriggerSec;
	}
#endif

public:
	static inline bool isEnabled = true;
	float maxDurationSec = 0.15f;
	float defaultSec = 0.06f;

private:
	SkeletalAnimatorComponent* animator = nullptr;
	ActionController* actionController = nullptr;
	TextRenderer* textRenderer = nullptr;
	float remainingSec = 0.f;
	// controller moves one frame later than animator
	float animScale = 1.f;
	float controllerScale = 1.f;

#ifndef NDEBUG
	const char* lastActionName = nullptr; // panel: last hit that asked for a freeze
	float lastTriggerSec = 0.f;
#endif
};
