#include "InputDevice.h"

#include "Gamepad.h"
#include "InputSettings.h"
#include "Keyboard.h"
#include "Mouse.h"

InputDevice DetectActiveDevice(InputDevice current, const Keyboard& keyboard, const Mouse& mouse, const Gamepad& gamepad, const InputSettings& settings)
{
	const Mouse::RawDelta move = mouse.GetFrameRawDelta();
	const int moveSq = move.x * move.x + move.y * move.y;
	const int moveThreshold = settings.mouseMoveActivity;

	const bool isKbMActive = keyboard.AnyKeyTriggered() || mouse.AnyButtonTriggered() || moveSq > moveThreshold * moveThreshold;
	const bool isPadActive = gamepad.HadActivity(settings);

	if (isKbMActive == isPadActive)
	{
		return current;
	}

	return isPadActive ? InputDevice::GAMEPAD : InputDevice::KEYBOARD_MOUSE;
}
