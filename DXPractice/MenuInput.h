#pragma once
#include <array>
#include <cstdint>

struct GameContext;
struct MenuBinding;
class Keyboard;

struct MenuIntent
{
	int move = 0; // -1 = up, 1 = down, 0 none 
	bool isConfirm = false;
	bool isBack = false;
};

class MenuInputReader
{
public:
	MenuIntent ReadIntent(const GameContext& context) const;

private:
	static bool WasTriggered(const MenuBinding& binding, const GameContext& context);
};
