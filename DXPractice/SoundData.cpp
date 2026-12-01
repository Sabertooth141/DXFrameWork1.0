#include "SoundData.h"

namespace
{
	std::vector<SoundDef> BuildSoundData()
	{
		return {
			{ .name = "test", .file = L"test.wav" },
			{ .name = "testBGM", .file = L"testBGM.wav", .type = SoundType::BGM, .volume = 0.5f},
		};
	}
}

const std::vector<SoundDef>& SoundData()
{
	static const std::vector<SoundDef>& data = BuildSoundData();
	return data;
}
