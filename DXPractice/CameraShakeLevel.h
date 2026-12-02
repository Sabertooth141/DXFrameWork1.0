#pragma once

enum class CameraShakeLevel
{
	LIGHT,
	MEDIUM,
	HEAVY
};

inline const char* CameraShakeLevelName(CameraShakeLevel level)
{
	switch (level)
	{
	case CameraShakeLevel::LIGHT:
		return "light";
	case CameraShakeLevel::MEDIUM:
		return "medium";
	case CameraShakeLevel::HEAVY:
		return "heavy";
	}

	return "?";
}
