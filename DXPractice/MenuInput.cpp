#include "MenuInput.h"

#include "Gamepad.h"
#include "GameContext.h"
#include "InputSettings.h"
#include "Keyboard.h"

MenuIntent MenuInputReader::ReadIntent(const GameContext& context) const
{
	const auto& bindings = context.inputSettings.menuBindings;
	MenuIntent intent;

	if (WasTriggered(bindings[Index(MenuButton::UP)], context))
	{
		intent.move -= 1;
	}
	if (WasTriggered(bindings[Index(MenuButton::DOWN)], context))
	{
		intent.move += 1;
	}

	intent.isConfirm = WasTriggered(bindings[Index(MenuButton::CONFIRM)], context);
	intent.isBack = WasTriggered(bindings[Index(MenuButton::BACK)], context);
	return intent;
}

bool MenuInputReader::WasTriggered(const MenuBinding& binding, const GameContext& context)
{
	// device edges only, a button held into the scene must not fire
	for (const unsigned char key : binding.keys)
	{
		if (key != 0 && context.keyboard.KeyIsTriggered(key))
		{
			return true;
		}
	}

	for (const GamepadButton pad : binding.pads)
	{
		if (context.gamepad.IsTriggered(pad))
		{
			return true;
		}
	}

	return false;
}