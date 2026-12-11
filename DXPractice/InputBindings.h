#pragma once
#include <array>
#include <cstdint>

class Gamepad;
class Mouse;
class Keyboard;

enum class InputButton : uint8_t
{
	ATTACK1,
	ATTACK2,
	ROLL,
	SPRINT,
	HEAL,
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
	DPAD_RIGHT,
	LSTICK_UP,
	LSTICK_DOWN,
	LSTICK_LEFT,
	LSTICK_RIGHT
};

// any one of these held = button held
struct ButtonBinding
{
	unsigned char key = 0;
	MouseButton mouse = MouseButton::NONE;
	GamepadButton pad = GamepadButton::NONE;
};

enum class MenuButton : uint8_t
{
	UP,
	DOWN,
	CONFIRM,
	BACK,
	COUNT
};

inline constexpr size_t menuButtonCount = static_cast<size_t>(MenuButton::COUNT);

constexpr size_t Index(MenuButton button)
{
	return static_cast<size_t>(button);
}

// menus act on presses only, two slots so d-pad + stick can share an action
struct MenuBinding
{
	std::array<unsigned char, 2> keys{};
	std::array<GamepadButton, 2> pads{};
};

bool IsBindingDown(const ButtonBinding& binding, const Keyboard& keyboard, const Mouse& mouse, const Gamepad& gamepad);
