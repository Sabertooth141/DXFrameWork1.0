#pragma once
#include <cstdint>

struct PlayerIntent;
class PlayerController;

enum class PlayerStateID : uint8_t
{
	LOCOMOTION,
	ACTION,
	KNOCKDOWN,
	COUNT
};

inline const char* ToString(PlayerStateID id)
{
	switch (id)
	{
	case PlayerStateID::LOCOMOTION:
		return "LOCOMOTION";
	case PlayerStateID::ACTION:
		return "ACTION";
	case PlayerStateID::KNOCKDOWN:
		return "KNOCKDOWN";
	default:
		return "NONE";
	}
}

// what the body is doing when a move starts: picks the matching entry point (roll start frame, running attack)
enum class MoveEntry : uint8_t
{
	STANDING,
	RUNNING,
	SPRINTING,
	ROLLING
};

inline const char* ToString(MoveEntry entry)
{
	switch (entry)
	{
	case MoveEntry::RUNNING:
		return "running";
	case MoveEntry::SPRINTING:
		return "sprinting";
	case MoveEntry::ROLLING:
		return "rolling";
	default:
		return "standing";
	}
}

class PlayerState
{
public:
	virtual ~PlayerState() = default;

	virtual void Enter(PlayerController& player)
	{
	}

	virtual void Update(PlayerController& player, const PlayerIntent& intent, float deltaTime)
	{
	}

	virtual void Exit(PlayerController& player)
	{
	}

	virtual void OnFrozen(PlayerController& player, const PlayerIntent& intent)
	{
	}

#ifndef NDEBUG
	virtual void Validate(const PlayerController& player) const
	{
	}

	virtual void DrawDebugUI(const PlayerController& player) const
	{
	}
#endif
};
