#pragma once
#include <cstdint>

enum class HitVfxLevel : uint8_t
{
	LIGHT = 0,
	MEDIUM = 1,
	HEAVY = 2,
};

inline constexpr int hitVfxLevelCount = 3;

// = the enumerator name (VFX panel, logs)
inline const char* HitVfxLevelName(HitVfxLevel level)
{
	switch (level)
	{
	case HitVfxLevel::LIGHT:
		return "LIGHT";
	case HitVfxLevel::MEDIUM:
		return "MEDIUM";
	case HitVfxLevel::HEAVY:
		return "HEAVY";
	}

	return "?";
}