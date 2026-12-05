#pragma once
#include <cstdint>

enum class InputButton : uint8_t
{
	ATTACK1,
	ATTACK2,
	ROLL,
	SPRINT,
	COUNT
};

inline constexpr size_t inputButtonCount = static_cast<size_t>(InputButton::COUNT);

constexpr size_t Index(InputButton button)
{
	return static_cast<size_t>(button);
}

enum class MouseButton : uint8_t
{
	NONE,
	LEFT,
	RIGHT
};

// own enum so bindings / settings don't pull in DirectXTK
enum class GamepadButton : uint8_t
{
	NONE,
	A,
	B,
	X,
	Y,
	LB,
	RB,
	LT,
	RT,
	LSTICK,
	RSTICK,
	START,
	BACK,
	DPAD_UP,
	DPAD_DOWN,
	DPAD_LEFT,
	DPAD_RIGHT
};

// any one of these held = button held
struct ButtonBinding
{
	unsigned char key = 0;
	MouseButton mouse = MouseButton::NONE;
	GamepadButton pad = GamepadButton::NONE;
};