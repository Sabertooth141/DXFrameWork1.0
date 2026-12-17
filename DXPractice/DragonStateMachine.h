#pragma once
#include <algorithm>
#include <memory>
#include <array>

#include "DragonState.h"

constexpr StateID GetParentState(StateID id)
{
	if (id < StateID::COUNT)
	{
		return stateParents[ToIndex(id)];
	}
	else
	{
		return StateID::NONE;
	}
}

constexpr size_t GetStateDepth(StateID id)
{
	size_t depth = 0;
	for (StateID currId = id; currId != StateID::NONE; currId = GetParentState(currId))
	{
		depth++;
	}

	return depth;
}

// true when id is parent or child
constexpr bool IsStateInside(StateID inId, StateID parent)
{
	for (StateID currId = inId; currId != StateID::NONE; currId = GetParentState(currId))
	{
		if (currId == parent)
		{
			return true;
		}
	}

	return false;
}

constexpr bool IsLeafState(StateID id)
{
	for (const StateID parent : stateParents)
	{
		if (parent == id)
		{
			return false;
		}
	}

	return id < StateID::COUNT;
}

constexpr StateID GetSharedParent(StateID from, StateID to)
{
	for (StateID curr = GetParentState(from); curr != StateID::NONE; curr = GetParentState(curr))
	{
		if (IsStateInside(to, curr))
		{
			return curr;
		}
	}

	return StateID::NONE;
}

constexpr size_t GetMaxStateDepth()
{
	size_t maxDepth = 0;
	for (size_t i = 0; i < ToIndex(StateID::COUNT); i++)
	{
		const size_t depth = GetStateDepth(static_cast<StateID>(i));
		maxDepth = (std::max)(depth, maxDepth);
	}

	return maxDepth;
}

inline constexpr size_t maxStateDepth = GetMaxStateDepth();

struct StatePath
{
	std::array<StateID, maxStateDepth> ids{};
	size_t count = 0;
};

constexpr StatePath BuildStatePath(StateID leafId)
{
	StatePath path;
	path.count = GetStateDepth(leafId);

	StateID currId = leafId;
	for (size_t i = path.count; i > 0; i--)
	{
		path.ids[i - 1] = currId;
		currId = GetParentState(currId);
	}

	return path;
}

class DragonStateMachine
{
public:
	void Register(StateID id, std::unique_ptr<DragonState> state);

	void Update(DragonAI& ai, float deltaTime);

	bool RequestTransition(const DragonAI& ai, StateID nextStateID);

	bool ForceTransition(StateID nextStateID);

	void ApplyPendingTransition(DragonAI& ai);

	DragonState* GetState(StateID id) const;

	StateID GetCurrentStateID() const
	{
		return currStateID;
	}

	StateID GetPendingStateID() const
	{
		return pendingStateID;
	}

	bool HasPendingTransition() const
	{
		return pendingStateID != StateID::NONE;
	}

	float GetTimeInState(StateID id) const
	{
		if (id < StateID::COUNT)
		{
			return timeInState[ToIndex(id)];
		}
		else
		{
			return 0.f;
		}
	}

private:
	bool CanEnter(StateID id) const;

private:
	std::array<std::unique_ptr<DragonState>, ToIndex(StateID::COUNT)> states;
	std::array<float, ToIndex(StateID::COUNT)> timeInState{};

	StateID currStateID = StateID::NONE;
	StateID pendingStateID = StateID::NONE;
	StateID lastIgnoredStateID = StateID::NONE;
};
