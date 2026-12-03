#pragma once
#include <array>
#include <cstdint>

class Keyboard;

enum class MenuButton : uint8_t
{
	UP,
	DOWN,
	CONFIRM,
	BACK,
	COUNT
};

struct MenuIntent
{
	int move = 0; // -1 = up, 1 = down, 0 none 
	bool isConfirm = false;
	bool isBack = false;
};

class MenuInputReader
{
public:
	MenuInputReader();

	MenuIntent ReadIntent(const Keyboard& keyboard) const;
	void Bind(MenuButton button, unsigned char primaryKey, unsigned char secondaryKey = 0);

private:
	struct MenuBinding
	{
		std::array<unsigned char, 2> keys{};
	};

	static constexpr size_t buttonCount = static_cast<size_t>(MenuButton::COUNT);

	static constexpr size_t Index(MenuButton button)
	{
		return static_cast<size_t>(button);
	}

	bool WasTriggered(MenuButton button, const Keyboard& keyboard) const;

private:
	std::array<MenuBinding, buttonCount> menuBindings;
};
