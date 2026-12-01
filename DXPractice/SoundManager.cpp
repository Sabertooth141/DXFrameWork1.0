#include "SoundManager.h"

#include <algorithm>
#include <Audio.h>

#include "TextRenderer.h"

#pragma comment(lib, "xaudio2.lib")

SoundManager::SoundManager() = default;

SoundManager::~SoundManager()
{
	Shutdown();
}

bool SoundManager::Init(TextRenderer& inTextRenderer)
{
	textRenderer = &inTextRenderer;

	const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (SUCCEEDED(comResult))
	{
		isComInit = true;
	}
	else if (comResult != RPC_E_CHANGED_MODE)
	{
#ifndef NDEBUG
		textRenderer->Log("[Sound] CoInitializeEx failed (0x%08X), no audio", static_cast<unsigned>(comResult));
#endif
		return false;
	}

	DirectX::AUDIO_ENGINE_FLAGS flags = DirectX::AudioEngine_Default;
#ifndef NDEBUG
	flags |= DirectX::AudioEngine_Debug;
#endif

	try
	{
		audioEngine = std::make_unique<DirectX::AudioEngine>(flags);
	}
	catch (const std::exception& exception)
	{
#ifndef NDEBUG
		textRenderer->Log("[Sound] AudioEngine failed: %s", exception.what());
#endif

		return false;
	}

	ApplyMasterVolume();
	LoadClips();
	return true;
}

void SoundManager::Update(float deltaTime)
{
	timeSec += deltaTime;

	if (!audioEngine)
	{
		return;
	}

	if (!audioEngine->Update() && audioEngine->IsCriticalError())
	{
#ifndef NDEBUG
		if (!isFatalLogged)
		{
			isFatalLogged = true;
			textRenderer->Log("[Sound] audio device lost");
		}
#endif
	}
}

void SoundManager::Shutdown()
{
	bgm.reset();
	bgmClip = nullptr;
	clips.clear();
	audioEngine.reset();

	if (isComInit)
	{
		CoUninitialize();
		isComInit = false;
	}
}

bool SoundManager::PlayOneShot(const std::string& name)
{
	const Clip* clip = FindClip(name);
	if (!clip || !clip->effect)
	{
		return false;
	}

	clip->effect->Play(GetFinalVolume(*clip->def), 0.f, 0.f);
	return true;
}

std::unique_ptr<DirectX::SoundEffectInstance> SoundManager::CreateVoice(const std::string& name, float sourceVolume)
{
	Clip* clip = FindClip(name);
	if (!clip || !clip->effect)
	{
		return nullptr;
	}

	assert(clip->def->type == SoundType::SFX && "sources play SFX, BGM goes through PlayBGM");

	if (timeSec - clip->lastPlaySec < clip->def->minIntervalSec)
	{
		return nullptr;
	}

	const SoundStats stats = GetStats();
	if (stats.playingOneShots + stats.playingInstances >= maxVoices)
	{
#ifndef NDEBUG
		textRenderer->Log("[Sound] voice cap (%zu) hit, %s skipped", maxVoices, name.c_str());
#endif
		return nullptr;
	}

	std::unique_ptr<DirectX::SoundEffectInstance> voice = clip->effect->CreateInstance();
	if (!voice)
	{
		return nullptr;
	}

	voice->SetVolume(sourceVolume * GetFinalVolume(*clip->def));

	if (clip->def->pitchVariation > 0.f)
	{
		std::uniform_real_distribution<float> semitones(-clip->def->pitchVariation, clip->def->pitchVariation);
		voice->SetPitch(semitones(rng) / 12.f); // DirectXTK pitch is in octaves
	}

	clip->lastPlaySec = timeSec;
	return voice;
}

bool SoundManager::PlayBGM(const std::string& name)
{
	Clip* clip = FindClip(name);
	if (!clip || !clip->effect)
	{
		return false;
	}

	assert(clip->def->type == SoundType::BGM && "PlayBGM with a sound that is not in the BGM category");

	StopBGM();
	bgm = clip->effect->CreateInstance();
	if (!bgm)
	{
		return false;
	}

	bgmClip = clip;
	bgm->SetVolume(GetFinalVolume(*clip->def));
	bgm->Play(true);
	return true;
}

void SoundManager::StopBGM()
{
	if (bgm)
	{
		bgm->Stop();
		bgm.reset();
	}

	bgmClip = nullptr;
}

void SoundManager::SetMasterVolume(float inVolume)
{
	masterVol = std::clamp(inVolume, 0.f, 1.f);
	ApplyMasterVolume();
}

void SoundManager::SetMuted(bool inIsMuted)
{
	isMuted = inIsMuted;
	ApplyMasterVolume();
}

void SoundManager::SetTypeVolume(SoundType type, float inVolume)
{
	typeVols[static_cast<size_t>(type)] = std::clamp(inVolume, 0.f, 1.f);

	if (type == SoundType::BGM && bgmClip)
	{
		bgm->SetVolume(GetFinalVolume(*bgmClip->def));
	}
}

void SoundManager::LoadClips()
{
	int loadedCount = 0;
	for (const SoundDef& def : SoundData())
	{
		assert(clips.find(def.name) == clips.end() && "duplicate sound name in SoundData");

		Clip clip;
		clip.def = &def;

		const std::wstring path = audioDir + def.file;
		try
		{
			clip.effect = std::make_unique<DirectX::SoundEffect>(audioEngine.get(), path.c_str());
			loadedCount += 1;
		}
		catch (const std::exception& e)
		{
#ifndef NDEBUG
			textRenderer->Log("[Sound] failed to load %s (%ls): %s", def.name, path.c_str(), e.what());
#endif
		}

		clips.emplace(def.name, std::move(clip));
	}

#ifndef NDEBUG
	textRenderer->Log("[Sound] ready: %d / %d clips loaded%s", loadedCount, static_cast<int>(SoundData().size()),
	                  audioEngine->IsAudioDevicePresent() ? "" : " (no audio device, silent)");
#endif
}

SoundManager::Clip* SoundManager::FindClip(const std::string& name)
{
	return const_cast<Clip*>(std::as_const(*this).FindClip(name));
}

const SoundManager::Clip* SoundManager::FindClip(const std::string& name) const
{
	const auto it = clips.find(name);
	assert(it != clips.end() && "sound name is not in SoundData");

	if (it == clips.end())
	{
		return nullptr;
	}

	return &it->second;
}

float SoundManager::GetFinalVolume(const SoundDef& def) const
{
	return def.volume * GetTypeVolume(def.type);
}

void SoundManager::ApplyMasterVolume() const
{
	if (audioEngine)
	{
		audioEngine->SetMasterVolume(isMuted ? 0.f : masterVol);
	}
}

bool SoundManager::IsAudioDevicePresent() const
{
	return audioEngine && audioEngine->IsAudioDevicePresent();
}

bool SoundManager::IsCriticalError() const
{
	return audioEngine && audioEngine->IsCriticalError();
}

SoundStats SoundManager::GetStats() const
{
	SoundStats stats;
	if (!audioEngine)
	{
		return stats;
	}

	const DirectX::AudioStatistics engineStats = audioEngine->GetStatistics();
	stats.playingOneShots = engineStats.playingOneShots;
	stats.playingInstances = engineStats.playingInstances;
	stats.allocatedVoices = engineStats.allocatedVoices;
	stats.audioBytes = engineStats.audioBytes;

	return stats;
}

bool SoundManager::IsLoaded(const std::string& name) const
{
	const Clip* clip = FindClip(name);
	return clip && clip->effect;
}

float SoundManager::GetLengthSec(const std::string& name) const
{
	const Clip* clip = FindClip(name);
	if (!clip || !clip->effect)
	{
		return -1.f;
	}

	return static_cast<float>(clip->effect->GetSampleDurationMS()) / 1000.f;
}

const char* SoundManager::GetBGMName() const
{
	return bgmClip ? bgmClip->def->name : nullptr;
}

bool SoundManager::HasSFX(const std::string& name) const
{
	const auto it = clips.find(name);
	return it != clips.end() && it->second.def->type == SoundType::SFX;
}
