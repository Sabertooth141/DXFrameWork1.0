#pragma once
#include <cstddef>
#include <cstdint>

// X(name, parent): a parent has to be listed above its children (checked below)
#define DRAGON_STATE_LIST(X)	\
	X(INTRO,		NONE)		\
	X(CALM,			INTRO)		\
	X(COMBAT,		NONE)		\
	X(GROUND,		COMBAT)		\
	X(TURN,			GROUND)		\
	X(ROAR,			GROUND)		\
	X(HIT_REACT,	GROUND)		\
	X(NEUTRAL,		GROUND)		\
	X(IDLE,			NEUTRAL)	\
	X(APPROACH,		NEUTRAL)	\
	X(REPOSITION,	NEUTRAL)	\
	X(ACTION,		GROUND)		\
	X(ATTACK,		ACTION)		\
	X(BACK_HOP,		ACTION)		\
	X(RECOVER,		ACTION)		\
	X(AIR,			COMBAT)		\
	X(TAKE_OFF,		AIR)		\
	X(AIR_AIM,		AIR)		\
	X(AIR_ATTACK,	AIR)		\
	X(AIR_RECOVER,	AIR)		\
	X(LAND,			AIR)		\
	X(DEAD,			NONE)

class DebugRenderer;
class DragonAI;

enum class StateID : uint8_t
{
#define X(name, parent) name,
	DRAGON_STATE_LIST(X)
#undef X
	COUNT,
	NONE = COUNT // no state: the parent of a top level state, or nothing pending
};

inline constexpr const char* stateIDNames[] =
{
#define X(name, parent) #name,
	DRAGON_STATE_LIST(X)
#undef X
};

inline constexpr StateID stateParents[] =
{
#define X(name, parent) StateID::parent,
	DRAGON_STATE_LIST(X)
#undef X
};

inline constexpr size_t ToIndex(StateID id)
{
	return static_cast<size_t>(id);
}

// parent above child = every walk up the tree ends, no cycles possible
constexpr bool AreParentsListedFirst()
{
	for (size_t i = 0; i < ToIndex(StateID::COUNT); i++)
	{
		if (stateParents[i] != StateID::NONE && ToIndex(stateParents[i]) >= i)
		{
			return false;
		}
	}

	return true;
}

static_assert(AreParentsListedFirst(), "DRAGON_STATE_LIST: a parent is listed below its child");

inline const char* ToString(StateID id)
{
	if (id < StateID::COUNT)
	{
		return stateIDNames[ToIndex(id)];
	}

	return "NONE";
}

enum class InterruptStateKind : uint8_t
{
	STAGGER,
	PHASE_CHANGE
};

class DragonState
{
public:
	virtual ~DragonState() = default;

	virtual void Enter(DragonAI& ai)
	{
	}

	virtual void Update(DragonAI& ai, float deltaTime)
	{
	}

	virtual void Exit(DragonAI& ai)
	{
	}

	// default to be true - change per state
	virtual bool CanBeInterrupted(InterruptStateKind kind) const
	{
		return true;
	}

#ifndef NDEBUG
	virtual void DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const
	{
	}

	virtual void DrawDebugUI(const DragonAI& ai) const
	{
	}
#endif
};
