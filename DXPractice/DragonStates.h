#pragma once
#include "DragonState.h"

struct AttackOption;

inline constexpr auto trackEndEvent = "TrackEnd";

enum class ComboDecision : uint8_t
{
	NONE, // no window yet in this combo
	PICKED,
	LINKED,
	MAX_CHAIN,
	PHASE_PENDING,
	NOTHING_VALID
};

inline const char* ToString(ComboDecision decision)
{
	switch (decision)
	{
	case ComboDecision::NONE:
		return "-";
	case ComboDecision::PICKED:
		return "picked";
	case ComboDecision::LINKED:
		return "linked";
	case ComboDecision::MAX_CHAIN:
		return "max chain";
	case ComboDecision::PHASE_PENDING:
		return "phase pending";
	case ComboDecision::NOTHING_VALID:
		return "nothing valid";
	}

	return "?";
}

class DragonCalmState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
#endif

public:
	const char* clipName = "Idle1";
	float aggroRadius = 15.f;
};

struct TurnClipSet
{
	const char* left90 = "Turn90L";
	const char* right90 = "Turn90R";
	const char* turn180 = "Turn180";
};

enum class TurnTarget : uint8_t
{
	PLAYER,
	POINT
};

class DragonTurnState : public DragonState
{
public:
	explicit DragonTurnState(TurnClipSet inClips = {}, TurnTarget inTarget = TurnTarget::PLAYER,
	                         StateID inNextStateID = StateID::COUNT);
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
#endif

private:
	StateID GetNextState(const DragonAI& ai) const;

	// angle to the target now: picks the clip
	float GetCurrAngleDeg(const DragonAI& ai) const;
	// angle the turn should end at: the warp target
	float GetDesiredAngleDeg(const DragonAI& ai, float leadSec) const;

	float PredictAngleDeg(const DragonAI& ai, float leadSec) const;

public:
	float minTurnDeg = 45.f;
	float turn180FromDeg = 135.f;
	float leadScale = 0.75f; // leads to player future pos when turning
	float minWarpScale = 0.5f;
	float maxWarpScale = 1.5f;

private:
	TurnClipSet clips;
	TurnTarget target;
	StateID nextStateID;

	bool isTurning = false;
	float finalWarpScale = 1.f;
	float targetYaw = 0.f;
};


class DragonRoarState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		if (kind == InterruptStateKind::STAGGER)
		{
			return !isEnrage;
		}

		return false;
	}

public:
	const char* clipName = "Roar";

private:
	bool isEnrage = false;
};


class DragonIdleState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

public:
	const char* clipName = "Idle1";
	float trackTurnRate = 40.f; // in deg, small tracks to player dir
};

class DragonApproachState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
#endif

public:
	const char* clipName = "WalkF";
	float trackTurnRate = 40.f; // in deg, small tracks to player dir

	float walkStrideSpeed = 147.7f; // measured in fbx; model units/s

private:
	float GetWalkSpeed(const DragonAI& ai) const;
};

class DragonAttackState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;
	void Exit(DragonAI& ai) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return kind != InterruptStateKind::PHASE_CHANGE;
	}

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
	void DrawDebugUI(const DragonAI& ai) const override;
#endif

private:
	// opener starts from enter | followup starts from update
	void StartAttack(DragonAI& ai, int attkIndex);
	// on combowindow frame
	bool TryChain(DragonAI& ai);

	void UpdateMotion(DragonAI& ai, float deltaTime);

public:
	int maxChainLength = 3;

private:
	const AttackOption* option = nullptr;
	bool isPlaying = false;
	bool isTracking = false;

	int chainCount = 0;
	ComboDecision lastDecision = ComboDecision::NONE;
	int decisionChainCount = 0;
};

class DragonRecoverState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return kind != InterruptStateKind::PHASE_CHANGE;
	}

public:
	const char* clipName = "Idle1";

private:
	float waitSec = 0.f;
};

class DragonAirRecoverState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

public:
	const char* clipName = "Idle3";
	float recoverSec = 1.f;

private:
	float waitSec = 0.f;
};

class DragonSequenceClipState : public DragonState
{
public:
	DragonSequenceClipState(const char* inClipName, StateID inNextState);

	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

private:
	const char* clipName;
	StateID nextState;
	bool isPlaying = false;
};

class DragonAirAimState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
#endif

public:
	const char* clipName = "FlyB";
	float retreatSpeed = 20.f;
	float retreatDistance = 10.f;
	float turnRate = 90.f;
	float aimToleranceDeg = 10.f;
	float minAimSec = 0.8f;
	float maxAimSec = 3.f;
};

class DragonAirAttackState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

#ifndef NDEBUG
	void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const override;
#endif

public:
	const char* clipName = "FlyAttk1";
	float trackSpeedDeg = 60.f;
	float strafeSpeed = 20.f;
	float strafeAccelSec = 0.15f;
	float strafeSlowdownSec = 0.6f;

private:
	bool isPlaying = false;
	bool isTracking = false;
};

class DragonDeadState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

public:
	const char* clipName = "Death1";
};

class DragonHitReactState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

private:
	bool isPlaying = false;
};

// back-off: FlyB played fast (its baked altitude is the hop), slides back along her facing, hands over to ATTACK
// rise = fade into FlyB | hang = FlyB at full weight | fall = FlyB -> Attk1 fade (dragon.json)
// the backward momentum keeps going through the landing and eases out during the breath
class DragonBackHopState : public DragonState
{
public:
	void Enter(DragonAI& ai) override;
	void Update(DragonAI& ai, float deltaTime) override;
	void Exit(DragonAI& ai) override;

	bool CanBeInterrupted(InterruptStateKind kind) const override
	{
		return false;
	}

public:
	const char* clipName = "FlyB";
	float flyBackSpeed = 2.5f; // FlyB playback, on top of the phase time scale

	float riseSec = 0.18f; // real seconds of the fade into FlyB
	float hangSec = 0.8f; // FlyB at full weight before the handover

	float accelSec = 0.6f;
	float slowdownSec = 0.8f; // starts at the handover, carried into the breath
	float turnRate = 90.f; // deg/s toward the player while airborne

private:
	float baseTimeScale = 1.f;
	float airSec = 1.f;
};
