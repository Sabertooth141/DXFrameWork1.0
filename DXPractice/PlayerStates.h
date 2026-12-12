#pragma once
#include <DirectXMath.h>
#include <cstdint>

#include "PlayerInput.h"
#include "PlayerState.h"

struct PlayerMove;
inline constexpr float instantTurnRate = 80.f;
inline constexpr auto comboWindowEvent = "ComboWindow";

class PlayerLocomotionState : public PlayerState
{
public:
	void Enter(PlayerController& player) override;
	void Update(PlayerController& player, const PlayerIntent& intent, float deltaTime) override;

private:
	void PlayLocomotionClip(PlayerController& player, const char* clipName) const;
	MoveEntry ReadEntry(const PlayerController& player) const;

public:
	// intent amounts, applied through LocomotionComponent
	float runSpeed = 3.7f;
	float sprintSpeed = 6.2f;
	float turnSpeed = 12.f;
	float locomotionFadeSec = 0.15f;

	// "after sprint": an attack this soon after the sprint loop stops still becomes the running attack
	float sprintGraceSec = 0.15f;

	// TODO: TEMP
	const char* idleClip = "IdleCombat";
	const char* runClip = "RunLoop";
	const char* sprintClip = "RunFastLoop";

private:
	float sprintGraceTimer = 0.f;
};

// for player attacks | action options if added
class PlayerActionState : public PlayerState
{
public:
	void Enter(PlayerController& player) override;
	void Update(PlayerController& player, const PlayerIntent& intent, float deltaTime) override;
	void Exit(PlayerController& player) override;
	void OnFrozen(PlayerController& player, const PlayerIntent& intent) override;

#ifndef NDEBUG
	void Validate(const PlayerController& player) const override;
	void DrawDebugUI(const PlayerController& player) const override;
#endif

private:
	const char* PickMove(ActionButton button, const PlayerMove* fromMove, MoveEntry entry = MoveEntry::STANDING);
	void StartMove(PlayerController& player, const char* moveName, const DirectX::XMFLOAT3& dir, float minFadeSec);

public:
	float lateChainFadeSec = 0.3f;

	// TODO: openers for each combo - object to change later
	const char* attackMove = "Combo1Attk1";
	const char* attack2Move = "Combo2Attk1";
	const char* runAttackMove = "RunAttk1"; // ATTACK1 from a sprint

	// roll entry points: same clip, started on the frame that matches the pose we come from
	const char* rollMove = "RollF";
	const char* rollRunMove = "RollFRun";
	const char* rollSprintMove = "RollFSprint";

private:
	InputBuffer inputBuffer;
	const PlayerMove* currMove = nullptr;
	MoveEntry currEntry = MoveEntry::STANDING; // of the opener, for the panel

	bool hasLoggedInvalidMove = false;
	bool wasRolling = false;
};

enum class KnockdownPhase : uint8_t
{
	FALLING, // launch arc + Death_RM
	DOWN, // lying on Death_RM's last frame, waiting for input or maxDownSec
	GETTING_UP // GetUpB, cancel opens at its ComboWindow
};

class PlayerKnockdownState : public PlayerState
{
public:
	void Enter(PlayerController& player) override;
	void Update(PlayerController& player, const PlayerIntent& intent, float deltaTime) override;
	void Exit(PlayerController& player) override;

#ifndef NDEBUG
	void DrawDebugUI(const PlayerController& player) const override;
#endif

private:
	void StartGetUp(PlayerController& player);

public:
	const char* knockdownClip = "Death_RM";
	const char* getUpClip = "GetUpB";

	float knockdownStartSec = 1.f; // skip Death_RM's stumble, start at the fall
	float knockdownFadeSec = 0.1f;
	float knockdownAirSec = 0.45f; // Death_RM's fall takes about this long
	float knockdownAirHeight = 0.4f;
	float knockdownPushDistance = 1.7f; // added to the clip's own ~0.8 m

	// Monster Hunter: stay down (hurtboxes off) until the player acts; get up on your own after this
	float maxDownSec = 3.f;

private:
	DirectX::XMFLOAT3 knockdownBackDir{};
	float knockdownTimer = 0.f;
	float knockdownGroundY = 0.f;

	KnockdownPhase phase = KnockdownPhase::FALLING;
	float downTimer = 0.f;
	bool isGetUpCancelOpen = false;
};