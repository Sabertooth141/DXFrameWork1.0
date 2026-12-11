#pragma once
#include <array>

#include "Win.h"
#include "InputBindings.h"

struct InputSettings
{
	InputSettings()
	{
		// during play
		playerBindings[Index(InputButton::ATTACK1)] = {.mouse = MouseButton::LEFT, .pad = GamepadButton::X};
		playerBindings[Index(InputButton::ATTACK2)] = {.mouse = MouseButton::RIGHT, .pad = GamepadButton::Y};
		playerBindings[Index(InputButton::ROLL)] = {.key = VK_SPACE, .pad = GamepadButton::A};
		playerBindings[Index(InputButton::SPRINT)] = {.key = VK_SHIFT, .pad = GamepadButton::RB};
		playerBindings[Index(InputButton::HEAL)] = {.key = 'F', .pad = GamepadButton::DPAD_RIGHT};

		// during menu
		menuBindings[Index(MenuButton::UP)] = {.keys = {'W', 0}, .pads = {GamepadButton::DPAD_UP, GamepadButton::LSTICK_UP}};
		menuBindings[Index(MenuButton::DOWN)] = {.keys = {'S', 0}, .pads = {GamepadButton::DPAD_DOWN, GamepadButton::LSTICK_DOWN}};
		menuBindings[Index(MenuButton::CONFIRM)] = {.keys = {VK_RETURN, 0}, .pads = {GamepadButton::A, GamepadButton::NONE}};
		menuBindings[Index(MenuButton::BACK)] = {.keys = {VK_ESCAPE, 0}, .pads = {GamepadButton::B, GamepadButton::NONE}};
	}

	std::array<ButtonBinding, inputButtonCount> playerBindings{};
	std::array<MenuBinding, menuButtonCount> menuBindings{};

	// camera
	ButtonBinding cameraSnapBinding{.key = 'Q', .pad = GamepadButton::LB};
	float mouseLookSens = 0.002f; // rad per raw count
	float padLookYawDeg = 180.f; // deg/s at full tilt
	float padLookPitchDeg = 120.f;
	bool isInvertY = false;

	float padStickActivity = 0.5f;
	float padTriggerActivity = 0.3f;
	int mouseMoveActivity = 4;
};
