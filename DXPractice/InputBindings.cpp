#include "InputBindings.h"

#include "Gamepad.h"
#include "Keyboard.h"
#include "Mouse.h"

bool IsBindingDown(const ButtonBinding& binding, const Keyboard& keyboard, const Mouse& mouse, const Gamepad& gamepad)
{
	if (binding.key != 0 && keyboard.KeyIsPressed(binding.key))
	{
		return true;
	}

	switch (binding.mouse)
	{
	case MouseButton::LEFT:
		if (mouse.LeftPressed())
		{
			return true;
		}
		break;
	case MouseButton::RIGHT:
		if (mouse.RightPressed())
		{
			return true;
		}
		break;
	case MouseButton::NONE:
		break;
	}

	return gamepad.IsDown(binding.pad);
}
