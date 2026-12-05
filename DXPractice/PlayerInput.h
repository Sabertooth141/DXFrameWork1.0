#pragma once
#include <array>
#include <cstdint>
#include <DirectXMath.h>

#include "InputBindings.h"

class Gamepad;
struct GameContext;
class Camera3D;
class Mouse;
class Keyboard;

enum class ActionButton : uint8_t
{
	NONE,
	ATTACK1,
	ATTACK2,
	ROLL
};

inline const char* ToString(ActionButton button)
{
	switch (button)
	{
	case ActionButton::ATTACK1:
		return "ATTACK1";
	case ActionButton::ATTACK2:
		return "ATTACK2";
	case ActionButton::ROLL:
		return "ROLL";
	default:
		return "-";
	}
}

struct PlayerIntent
{
	DirectX::XMFLOAT3 moveDir{};
	bool isSprinting = false;
	ActionButton pressedInput = ActionButton::NONE;

	bool HasMove() const
	{
		return moveDir.x != 0.f || moveDir.z != 0.f;
	}
};

class PlayerInputReader
{
public:
	PlayerIntent ReadIntent(const GameContext& context);

private:
	static bool IsDown(const ButtonBinding& binding, const Keyboard& keyboard, const Mouse& mouse, const Gamepad& gamepad);
	DirectX::XMFLOAT3 ReadMove(const Keyboard& keyboard, const Camera3D& cam) const;

	std::array<bool, inputButtonCount> wasDown{};
};

class InputBuffer
{
public:
	void Update(ActionButton pressedInput, float deltaTime);
	void Clear();

	ActionButton Get() const
	{
		return bufferedAction;
	}

	bool HasAttack() const
	{
		return bufferedAction == ActionButton::ATTACK1 || bufferedAction == ActionButton::ATTACK2;
	}

	float GetAgeSec() const
	{
		return ageSec;
	}

public:
	float bufferSec = 0.4f;

private:
	ActionButton bufferedAction = ActionButton::NONE;
	float ageSec = 0.f;
};
