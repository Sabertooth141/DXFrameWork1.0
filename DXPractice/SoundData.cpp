#include "SoundData.h"

namespace
{
	std::vector<SoundDef> BuildSoundData()
	{
		return {
			{.name = "test", .file = L"test.wav", .pitchVariation = 1.f, .minIntervalSec = 0.1f},
			{.name = "testBGM", .file = L"testBGM.wav", .type = SoundType::BGM, .volume = 0.5f},

			// player hit feedback (placeholders until the real files are in)
			{.name = "hitDealt", .file = L"test.wav", .pitchVariation = 0.5f, .minIntervalSec = 0.05f},
			{.name = "hitTaken", .file = L"test.wav", .minIntervalSec = 0.05f},
		};
	}
}

const std::vector<SoundDef>& SoundData()
{
	static const std::vector<SoundDef>& data = BuildSoundData();
	return data;
}
