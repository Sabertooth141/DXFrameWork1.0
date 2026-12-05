#pragma once
#include <cstdint>

class Gamepad;
struct InputSettings;
class Mouse;
class Keyboard;

enum class InputDevice : uint8_t
{
	KEYBOARD_MOUSE,
	GAMEPAD
};

inline const char* ToString(InputDevice device)
{
	switch (device)
	{
	case InputDevice::KEYBOARD_MOUSE:
		return "KBM";
	case InputDevice::GAMEPAD:
		return "GAMEPAD";
	default:
		return "-";
	}
}

// last used device, sticky when nothing happened
InputDevice DetectActiveDevice(InputDevice current, const Keyboard& keyboard, const Mouse& mouse,
	const Gamepad& gamepad, const InputSettings& settings);
