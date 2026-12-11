#pragma once
#include <memory>

#include "HealthComponent.h"
#include "MonoBehavior.h"
#include "PlayerInput.h"
#include "PlayerState.h"

class RecoveryComponent;
class HitstopComponent;
class ActionController;
enum class ActionButton : uint8_t;
struct PlayerIntent;
struct ActionDef;
class HitVolumeComponent;
class SkeletalAnimatorComponent;
class HealthComponent;
class LocomotionComponent;
class TransformComponent;
class Camera3D;

// controller passes requests directly to action layer
struct ActionRequest
{
	ActionButton button = ActionButton::NONE;
	DirectX::XMFLOAT3 dir{};
	bool isLateChain = false;
	MoveEntry entry = MoveEntry::STANDING;
};

class PlayerController : public MonoBehavior
{
public:
	void Awake() override;
	void Start() override;
	void Update(float deltaTime) override;

#ifndef NDEBUG
	void DrawDebugUI() override;
#endif

	// public for manipulation from state machine
	void RequestAction(ActionButton button, const DirectX::XMFLOAT3& dir, bool isLateChain, MoveEntry entry = MoveEntry::STANDING);

	bool RequestState(PlayerStateID nextID, bool isRunNow = false);
	void ForceState(PlayerStateID nextID, bool isRunNow = false);

	TransformComponent& GetTransform() const;

	SkeletalAnimatorComponent& GetAnimator() const
	{
		return *animator;
	}

	LocomotionComponent& GetLocomotion() const
	{
		return *locomotion;
	}

	ActionController& GetActionController() const
	{
		return *actionController;
	}

	HitVolumeComponent* GetHitVolume() const
	{
		return hitVolume;
	}

	const DirectX::XMFLOAT3& GetHitDir() const
	{
		return hitDir;
	}

	bool IsDead() const;

	// set by StartAction, played by PlayerActionState::Enter
	const ActionDef* GetRequestedAction() const
	{
		return requestedAction;
	}

	float GetRequestedMinFade() const
	{
		return requestedMinFadeSec;
	}

	const ActionRequest& GetActionRequest() const
	{
		return actionRequest;
	}

	RecoveryComponent* GetRecovery() const
	{
		return recovery;
	}

private:
	void RegisterStates();
	PlayerState* GetState(PlayerStateID id) const;
	void ApplyPendingTransition(const PlayerIntent& intent, float deltaTime);

	void ApplyRootMotion();

private:
	const Camera3D* cam = nullptr;
	HealthComponent* health = nullptr;
	LocomotionComponent* locomotion = nullptr;
	SkeletalAnimatorComponent* animator = nullptr;
	HitVolumeComponent* hitVolume = nullptr;
	HitstopComponent* hitstop = nullptr;
	RecoveryComponent* recovery = nullptr;
	PlayerInputReader inputReader;

	static constexpr auto noState = PlayerStateID::COUNT;
	std::array<std::unique_ptr<PlayerState>, static_cast<size_t>(PlayerStateID::COUNT)> states;
	PlayerStateID currStateID = PlayerStateID::LOCOMOTION;
	PlayerStateID pendingStateID = noState;
	bool isPendingRunNow = false;

	ActionController* actionController = nullptr;
	ActionRequest actionRequest;

	const ActionDef* requestedAction = nullptr;
	float requestedMinFadeSec = 0.f;

	bool isKnockdownPending = false;
	DirectX::XMFLOAT3 hitDir{};

#ifndef NDEBUG
	PlayerIntent debugIntent{}; // last read intent, for the panel
#endif
};