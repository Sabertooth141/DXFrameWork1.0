#pragma once
#include <array>
#include <intsafe.h>
#include <mutex>
#include <string>
#include <unordered_map>

#include "SoundData.h"

namespace DirectX
{
	class AudioEngine;
	class SoundEffect;
	class SoundEffectInstance;
}

enum class SoundType : uint8_t;
class TextRenderer;

class SoundManager
{
public:
	SoundManager();
	~SoundManager();

	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	bool Init(TextRenderer& inTextRenderer);

	void Update(float deltaTime);
	void Shutdown();

	bool PlayOneShot(const std::string& name);

	bool PlayBGM(const std::string& name);
	void StopBGM();

	void SetMasterVolume(float inVolume);

	float GetMasterVolume() const
	{
		return masterVol;
	}

	void SetMuted(bool inIsMuted);

	bool IsMuted() const
	{
		return isMuted;
	}

	void SetTypeVolume(SoundType type, float inVolume);

	float GetTypeVolume(SoundType type) const
	{
		return typeVols[static_cast<SIZE_T>(type)];
	}

private:
	struct Clip
	{
		const SoundDef* def = nullptr;
		std::unique_ptr<DirectX::SoundEffect> effect;
	};

	void LoadClips();
	Clip* FindClip(const std::string& name);
	float GetFinalVolume(const SoundDef& def) const;
	void ApplyMasterVolume() const;

private:
	TextRenderer* textRenderer = nullptr;
	std::unique_ptr<DirectX::AudioEngine> audioEngine;
	std::unordered_map<std::string, Clip> clips;

	std::unique_ptr<DirectX::SoundEffectInstance> bgm;
	const Clip* bgmClip = nullptr;

	float masterVol = 1.f;
	bool isMuted = false;
	std::array<float, static_cast<size_t>(SoundType::COUNT)> typeVols{1.f, 1.f};

	bool isComInit = false;

	const std::wstring audioDir = L"../../assets/audio/";
};
