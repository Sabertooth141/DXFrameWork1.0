#pragma once
#include <cstdint>
#include <vector>

enum class SoundType : uint8_t
{
	SFX,
	BGM,
	COUNT
};

inline const char* ToString(SoundType inType)
{
	switch (inType)
	{
	case SoundType::SFX:
		return "SFX";
	case SoundType::BGM:
		return "BGM";
	default:
		return "NONE";
	}
}

struct SoundDef
{
	const char* name;
	const wchar_t* file;
	SoundType type = SoundType::SFX;
	float volume = 1.f;

	float pitchVariation = 0.f;
	float minIntervalSec = 0.f;
};

const std::vector<SoundDef>& SoundData();
