#pragma once
#include <array>
#include <memory>
#include <algorithm>

#include "DragonAttackData.h"
#include "DragonAttackSelector.h"
#include "DragonPerception.h"
#include "DragonState.h"
#include "DragonStateMachine.h"
#include "DragonStrafeMotion.h"
#include "HitVolumeComponent.h"
#include "MonoBehavior.h"

class ActionController;
class LocomotionComponent;
class HealthComponent;
class SkeletalAnimatorComponent;
class TransformComponent;

class DragonAI : public MonoBehavior
{
public:
	void Start() override;
	void Update(float deltaTime) override;

	bool RequestStateTransition(StateID nextStateID);
	bool RequestAttack(int attkIndex);

	void OnHitDealt(const HitEvent& event) override;

	void EnterPhase2();

#ifndef NDEBUG
	void DrawDebugUI() override;
	void DrawDebugGizmos(DebugRenderer& debugRenderer) const override;
	void ValidateActionData() const;
#endif

	StateID GetCurrStateID() const
	{
		return stateMachine.GetCurrentStateID();
	}

	float GetTimeInState() const
	{
		return stateMachine.GetTimeInState(stateMachine.GetCurrentStateID());
	}

	SkeletalAnimatorComponent& GetAnimator() const
	{
		return *animator;
	}

	TransformComponent& GetTransform() const
	{
		return *transform;
	}

	LocomotionComponent& GetLocomotion() const
	{
		return *locomotion;
	}

	HitVolumeComponent* GetHitVolume() const
	{
		return hitVolume;
	}

	const Perception& GetPerception() const
	{
		return perception;
	}

	bool WasDamagedThisFrame() const
	{
		return wasDamaged;
	}

	float GetStaggerThreshold() const
	{
		return (std::min)(staggerThresholdStart + staggerThresholdStep * static_cast<float>(staggerCount), staggerThresholdMax);
	}

	DirSector GetStaggerDir() const
	{
		return staggerDir;
	}

	bool IsInCombat() const
	{
		return isInCombat;
	}

	void SetInCombat(bool inCombat)
	{
		isInCombat = inCombat;
	}

	DragonAttackSelector& GetAttackSelector()
	{
		return attackSelector;
	}

	const DragonAttackSelector& GetAttackSelector() const
	{
		return attackSelector;
	}

	void SetCurrAttkIndex(int attkIndex)
	{
		currAttkIndex = attkIndex;
	}

	int GetCurrAttkIndex() const
	{
		return currAttkIndex;
	}

	bool HasAttackHit() const
	{
		return hasAttackHit;
	}

	void ClearAttackHit()
	{
		hasAttackHit = false;
	}

	bool IsEnraging() const
	{
		return isEnraging;
	}

	StrafeMotion& GetStrafeMotion()
	{
		return strafeMotion;
	}

	float GetActionRecoverScale() const
	{
		return currRecoverScale;
	}

	ActionController& GetActionController() const
	{
		return *actionController;
	}

	int GetCurrPhase() const
	{
		return currPhase;
	}

	bool IsPhaseChangePending() const
	{
		return isPhaseChangePending;
	}

	const SelectorSpace& GetSelectorSpace() const
	{
		return selectorSpace;
	}

	DirectX::XMFLOAT2 GetTurnTargetPointXZ() const
	{
		return turnTargetPointXZ;
	}

	void SetTargetPointXZ(DirectX::XMFLOAT2 point)
	{
		turnTargetPointXZ = point;
	}

private:
	void RegisterStates();
	void BindHealthCallbacks();
	void CheckAnyStateTransition();
	bool ForceStateTransition(StateID nextStateID);
	bool CanCurrentBeInterrupted(InterruptStateKind kind) const;
	void ApplyPendingTransition();
	static bool CarriesMotion(StateID id);

	void BeginPhaseChange();
	const GameObject* FindPlayer() const;

private:
	SkeletalAnimatorComponent* animator = nullptr;
	TransformComponent* transform = nullptr;
	HealthComponent* health = nullptr;
	LocomotionComponent* locomotion = nullptr;
	HitVolumeComponent* hitVolume = nullptr;
	ActionController* actionController = nullptr;

	DragonStateMachine stateMachine;
	bool isInCombat = false;

	Perception perception;
	StrafeMotion strafeMotion;
	DragonAttackSelector attackSelector{DragonAttackData()};
	int currPhase = 1;
	float phase2TimeScale = 1.f;
	float phase2RecoverScale = 0.75f;
	float normalRecoverScale = 1.f;
	float currRecoverScale = 1.f;

	// turn
	DirectX::XMFLOAT2 turnTargetPointXZ{};

	// attack
	int currAttkIndex = -1;
	bool hasAttackHit = false;

	// flags by health callbacks
	bool isDeathPending = false;
	bool isPhaseChangePending = false;
	bool isEnraging = false;
	bool wasDamaged = false;

	// stagger
	float staggerMeter = 0.f;
	float staggerThresholdStart = 8.f;
	float staggerThresholdStep = 4.f;
	float staggerThresholdMax = 20.f;
	int staggerCount = 0;
	bool isStaggerPending = false;
	DirSector staggerDir = DirSector::FRONT;
	DirectX::XMFLOAT3 staggerContactPoint{};
	bool hasStaggerContact = false;

	SelectorSpace selectorSpace;

#ifndef NDEBUG
	const char* staggerDropReason = nullptr;
	StateID staggerDroppedIn = StateID::NONE;
#endif
};
