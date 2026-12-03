#include "MenuInput.h"

#include "Keyboard.h"
#include "Win.h"

MenuInputReader::MenuInputReader()
{
	Bind(MenuButton::UP, 'W');
	Bind(MenuButton::DOWN, 'S');
	Bind(MenuButton::CONFIRM, VK_RETURN);
	Bind(MenuButton::BACK, VK_ESCAPE);
}

MenuIntent MenuInputReader::ReadIntent(const Keyboard& keyboard) const
{
	MenuIntent intent;

	if (WasTriggered(MenuButton::UP, keyboard))
	{
		intent.move -= 1;
	}
	if (WasTriggered(MenuButton::DOWN, keyboard))
	{
		intent.move += 1;
	}

	intent.isConfirm = WasTriggered(MenuButton::CONFIRM, keyboard);
	intent.isBack = WasTriggered(MenuButton::BACK, keyboard);
	return intent;
}

void MenuInputReader::Bind(MenuButton button, unsigned char primaryKey, unsigned char secondaryKey)
{
	menuBindings[Index(button)].keys = {primaryKey, secondaryKey};
}

bool MenuInputReader::WasTriggered(MenuButton button, const Keyboard& keyboard) const
{
	for (const unsigned char key : menuBindings[Index(button)].keys)
	{
		if (key != 0 && keyboard.KeyIsTriggered(key))
		{
			return true;
		}
	}

	// TODO: controller support here
	return false;
}
