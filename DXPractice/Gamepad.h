#pragma once
#include <GamePad.h>

#include "InputBindings.h"

struct InputSettings;
class TextRenderer;

class Gamepad
{
public:
	Gamepad() = default;
	~Gamepad();
	Gamepad(const Gamepad&) = delete;
	Gamepad& operator=(const Gamepad&) = delete;

	bool Init(TextRenderer& textRenderer);
	void Shutdown();
	void Update(); // once per frame, before anything reads input

	bool IsConnected() const
	{
		return state.IsConnected();
	}

	const DirectX::GamePad::State& GetState() const
	{
		return state;
	}

	const DirectX::GamePad::ButtonStateTracker& GetTracker() const
	{
		return tracker;
	}

	bool HadActivity(const InputSettings& settings) const;
	bool IsDown(GamepadButton button) const;
	bool IsTriggered(GamepadButton button) const;

private:
	std::unique_ptr<DirectX::GamePad> pad;
	DirectX::GamePad::State state{};
	DirectX::GamePad::ButtonStateTracker tracker;
	bool isComInit = false;
};
