#pragma once
#include <array>
#include <string>

enum class CameraShakeLevel
{
	LIGHT,
	MEDIUM,
	HEAVY,
	FULL
};

inline constexpr std::array<CameraShakeLevel, 4> cameraShakeLevels = {
	CameraShakeLevel::LIGHT, CameraShakeLevel::MEDIUM, CameraShakeLevel::HEAVY, CameraShakeLevel::FULL
};

namespace CameraShakeEvents
{
	inline const std::string shake = "CameraShake"; // param = level name
	inline const std::string holdStart = "CameraShakeStart"; // param = level name, held until holdEnd or the clip ends
	inline const std::string holdEnd = "CameraShakeEnd";

	inline bool TakesLevel(const std::string& eventName)
	{
		return eventName == shake || eventName == holdStart;
	}
}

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
	case CameraShakeLevel::FULL:
		return "full";
	}

	return "?";
}

// marker params are editable data: unknown names return false so the caller can log and skip
inline bool TryParseCameraShakeLevel(const std::string& name, CameraShakeLevel& outLevel)
{
	for (CameraShakeLevel level : cameraShakeLevels)
	{
		if (name == CameraShakeLevelName(level))
		{
			outLevel = level;
			return true;
		}
	}

	return false;
}
