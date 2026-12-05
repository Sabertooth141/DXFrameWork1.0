#include "Gamepad.h"

#include "InputSettings.h"
#include "TextRenderer.h"

Gamepad::~Gamepad()
{
	Shutdown();
}

bool Gamepad::Init(TextRenderer& textRenderer)
{
	const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (SUCCEEDED(comResult))
	{
		isComInit = true;
	}
	else if (comResult != RPC_E_CHANGED_MODE)
	{
#ifndef NDEBUG
		textRenderer.Log("[Gamepad] CoInitializeEx failed (0x%08X), no gamepad", static_cast<unsigned>(comResult));
#endif
		return false;
	}

	try
	{
		pad = std::make_unique<DirectX::GamePad>();
	}
	catch (const std::exception& exception)
	{
#ifndef NDEBUG
		textRenderer.Log("[Gamepad] init failed: %s", exception.what());
#endif
		return false;
	}

	return true;
}

void Gamepad::Shutdown()
{
	pad.reset();

	if (isComInit)
	{
		CoUninitialize();
		isComInit = false;
	}
}

void Gamepad::Update()
{
	if (!pad)
	{
		return;
	}

	state = pad->GetState(DirectX::GamePad::c_MostRecent, DirectX::GamePad::DEAD_ZONE_CIRCULAR);
	if (!state.IsConnected())
	{
		tracker.Reset();
		return;
	}

	tracker.Update(state);
}

bool Gamepad::HadActivity(const InputSettings& settings) const
{
	if (!state.IsConnected())
	{
		return false;
	}

	const DirectX::GamePad::ButtonStateTracker::ButtonState buttons[] =
	{
		tracker.a, tracker.b, tracker.x, tracker.y,
		tracker.leftShoulder, tracker.rightShoulder,
		tracker.leftStick, tracker.rightStick,
		tracker.back, tracker.start,
		tracker.dpadUp, tracker.dpadDown, tracker.dpadLeft, tracker.dpadRight
	};

	for (const DirectX::GamePad::ButtonStateTracker::ButtonState button : buttons)
	{
		if (button == DirectX::GamePad::ButtonStateTracker::PRESSED)
		{
			return true;
		}
	}

	const auto& sticks = state.thumbSticks;
	const float stickSq = settings.padStickActivity * settings.padStickActivity;

	if (sticks.leftX * sticks.leftX + sticks.leftY * sticks.leftY > stickSq ||
		sticks.rightX * sticks.rightX + sticks.rightY * sticks.rightY > stickSq)
	{
		return true;
	}

	return state.triggers.left > settings.padTriggerActivity ||
		state.triggers.right > settings.padTriggerActivity;
}

bool Gamepad::IsDown(GamepadButton button) const
{
	if (!state.IsConnected())
	{
		return false;
	}

	switch (button)
	{
	case GamepadButton::A:
		return state.IsAPressed();
	case GamepadButton::B:
		return state.IsBPressed();
	case GamepadButton::X:
		return state.IsXPressed();
	case GamepadButton::Y:
		return state.IsYPressed();
	case GamepadButton::LB:
		return state.IsLeftShoulderPressed();
	case GamepadButton::RB:
		return state.IsRightShoulderPressed();
	case GamepadButton::LT:
		return state.IsLeftTriggerPressed();
	case GamepadButton::RT:
		return state.IsRightTriggerPressed();
	case GamepadButton::LSTICK:
		return state.IsLeftStickPressed();
	case GamepadButton::RSTICK:
		return state.IsRightStickPressed();
	case GamepadButton::START:
		return state.IsStartPressed();
	case GamepadButton::BACK:
		return state.IsBackPressed();
	case GamepadButton::DPAD_UP:
		return state.IsDPadUpPressed();
	case GamepadButton::DPAD_DOWN:
		return state.IsDPadDownPressed();
	case GamepadButton::DPAD_LEFT:
		return state.IsDPadLeftPressed();
	case GamepadButton::DPAD_RIGHT:
		return state.IsDPadRightPressed();
	case GamepadButton::LSTICK_UP:
		return state.IsLeftThumbStickUp();
	case GamepadButton::LSTICK_DOWN:
		return state.IsLeftThumbStickDown();
	case GamepadButton::LSTICK_LEFT:
		return state.IsLeftThumbStickLeft();
	case GamepadButton::LSTICK_RIGHT:
		return state.IsLeftThumbStickRight();
	case GamepadButton::NONE:
	default:
		return false;
	}
}

bool Gamepad::IsTriggered(GamepadButton button) const
{
	if (!state.IsConnected())
	{
		return false;
	}

	using Tracker = DirectX::GamePad::ButtonStateTracker;
	Tracker::ButtonState buttonState = Tracker::UP;

	switch (button)
	{
	case GamepadButton::A:
		buttonState = tracker.a;
		break;
	case GamepadButton::B:
		buttonState = tracker.b;
		break;
	case GamepadButton::X:
		buttonState = tracker.x;
		break;
	case GamepadButton::Y:
		buttonState = tracker.y;
		break;
	case GamepadButton::LB:
		buttonState = tracker.leftShoulder;
		break;
	case GamepadButton::RB:
		buttonState = tracker.rightShoulder;
		break;
	case GamepadButton::LT:
		buttonState = tracker.leftTrigger;
		break;
	case GamepadButton::RT:
		buttonState = tracker.rightTrigger;
		break;
	case GamepadButton::LSTICK:
		buttonState = tracker.leftStick;
		break;
	case GamepadButton::RSTICK:
		buttonState = tracker.rightStick;
		break;
	case GamepadButton::START:
		buttonState = tracker.start;
		break;
	case GamepadButton::BACK:
		buttonState = tracker.back;
		break;
	case GamepadButton::DPAD_UP:
		buttonState = tracker.dpadUp;
		break;
	case GamepadButton::DPAD_DOWN:
		buttonState = tracker.dpadDown;
		break;
	case GamepadButton::DPAD_LEFT:
		buttonState = tracker.dpadLeft;
		break;
	case GamepadButton::DPAD_RIGHT:
		buttonState = tracker.dpadRight;
		break;
	case GamepadButton::LSTICK_UP:
		buttonState = tracker.leftStickUp;
		break;
	case GamepadButton::LSTICK_DOWN:
		buttonState = tracker.leftStickDown;
		break;
	case GamepadButton::LSTICK_LEFT:
		buttonState = tracker.leftStickLeft;
		break;
	case GamepadButton::LSTICK_RIGHT:
		buttonState = tracker.leftStickRight;
		break;
	case GamepadButton::NONE:
	default:
		break;
	}

	return buttonState == Tracker::PRESSED;
}