#pragma once
#include <array>

#include "Win.h"
#include "InputBindings.h"

struct InputSettings
{
	InputSettings()
	{
		playerBindings[Index(InputButton::ATTACK1)] = { .mouse = MouseButton::LEFT, .pad = GamepadButton::X };
		playerBindings[Index(InputButton::ATTACK2)] = { .mouse = MouseButton::RIGHT, .pad = GamepadButton::Y };
		playerBindings[Index(InputButton::ROLL)] = { .key = VK_SPACE, .pad = GamepadButton::A };
		playerBindings[Index(InputButton::SPRINT)] = { .key = VK_SHIFT, .pad = GamepadButton::RT };
	}

	std::array<ButtonBinding, inputButtonCount> playerBindings{};

	float padStickActivity = 0.f;
	float padTriggerActivity = 0.3f;
	int mouseMoveActivity = 4;
};