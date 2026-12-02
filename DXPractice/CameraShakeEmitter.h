#pragma once
#include "CameraShakeLevel.h"
#include "MonoBehavior.h"

class SkeletalAnimatorComponent;
class ActionController;
class CameraShake;
struct ActionDef;

class CameraShakeEmitter : public MonoBehavior
{
public:
	void Awake() override;
	void Start() override;
	void LateUpdate(float deltaTime) override;

	void OnHitDealt(const HitEvent& event) override;
	void OnHitTaken(const HitEvent& event) override;

private:
	void ShakeForAction(const ActionDef* action, const char* source) const;
	void StopHold(const char* reason);

public:
	bool isShakingOnHitDealt = false;
	bool isShakingOnHitTaken = false;

	CameraShakeLevel fallBackShakeLevel = CameraShakeLevel::LIGHT;

private:
	CameraShake* cameraShake = nullptr;
	ActionController* actionController = nullptr;
	SkeletalAnimatorComponent* animator = nullptr;

	bool isHolding = false;
	CameraShakeLevel heldLevel = CameraShakeLevel::LIGHT;
	std::string heldClip;
};

