#include "DragonStateMachine.h"

#include "DragonAI.h"
#include "TextRenderer.h"

// the transition rules, checked on every build
static_assert(GetSharedParent(StateID::ATTACK, StateID::RECOVER) == StateID::ACTION);
static_assert(GetSharedParent(StateID::ATTACK, StateID::HIT_REACT) == StateID::GROUND);
static_assert(GetSharedParent(StateID::ATTACK, StateID::TAKE_OFF) == StateID::COMBAT);
static_assert(GetSharedParent(StateID::ATTACK, StateID::DEAD) == StateID::NONE);
static_assert(GetSharedParent(StateID::ATTACK, StateID::ATTACK) == StateID::ACTION);
static_assert(GetSharedParent(StateID::NONE, StateID::CALM) == StateID::NONE);

void DragonStateMachine::Register(StateID id, std::unique_ptr<DragonState> state)
{
	states[ToIndex(id)] = std::move(state);
}

void DragonStateMachine::Update(DragonAI& ai, float deltaTime)
{
	const StatePath path = BuildStatePath(currStateID);

	for (size_t i = 0; i < path.count; i++)
	{
		timeInState[ToIndex(path.ids[i])] += deltaTime;
	}

	for (size_t i = 0; i < path.count && !HasPendingTransition(); i++)
	{
		GetState(path.ids[i])->Update(ai, deltaTime);
	}
}

bool DragonStateMachine::RequestTransition(const DragonAI& ai, StateID nextStateID)
{
	if (HasPendingTransition())
	{
#ifndef NDEBUG
		ai.textRenderer->Log("[DragonAI] %s ignored, %s already pending", ToString(nextStateID), ToString(pendingStateID));
#endif
		return false;
	}

	if (!CanEnter(nextStateID))
	{
#ifndef NDEBUG
		if (nextStateID != lastIgnoredStateID)
		{
			ai.textRenderer->Log("[DragonAI] %s is a group or has no state object, ignored", ToString(nextStateID));
		}
#endif

		lastIgnoredStateID = nextStateID;
		return false;
	}

	pendingStateID = nextStateID;
	return true;
}

bool DragonStateMachine::ForceTransition(StateID nextStateID)
{
	if (!CanEnter(nextStateID))
	{
		return false;
	}

	pendingStateID = nextStateID;
	return true;
}

void DragonStateMachine::ApplyPendingTransition(DragonAI& ai)
{
	if (!HasPendingTransition())
	{
		return;
	}

	const StateID prevStateID = currStateID;
	const StateID nextStateID = pendingStateID;
	const StateID sharedParentID = GetSharedParent(prevStateID, nextStateID);
	
	pendingStateID = StateID::NONE;
	lastIgnoredStateID = StateID::NONE;

	// reset all state up until parent
	for (StateID id = prevStateID; id != sharedParentID; id = GetParentState(id))
	{
		GetState(id)->Exit(ai);
	}

	currStateID = nextStateID;

	// state init, skip shared parents cuz alrdy inside group
	const StatePath path = BuildStatePath(nextStateID);
	for (size_t i = GetStateDepth(sharedParentID); i < path.count; i++)
	{
		timeInState[ToIndex(path.ids[i])] = 0.f;
		GetState(path.ids[i])->Enter(ai);
	}
}

DragonState* DragonStateMachine::GetState(StateID id) const
{
	if (id >= StateID::COUNT)
	{
		return nullptr;
	}

	return states[ToIndex(id)].get();
}

bool DragonStateMachine::CanEnter(StateID id) const
{
	if (!IsLeafState(id))
	{
		return false;
	}

	for (StateID currId = id; currId != StateID::NONE; currId = GetParentState(currId))
	{
		if (!GetState(currId))
		{
			return false;
		}
	}

	return true;
}
