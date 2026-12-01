#include "AudioSourceComponent.h"

#include <audio.h>
#include <set>

#include "AnimSetComponent.h"
#include "AudioSystem.h"
#include "GameContext.h"
#include "GameObject.h"
#include "SkeletalAnimatorComponent.h"
#include "SoundManager.h"
#include "TextRenderer.h"

AudioSourceComponent::AudioSourceComponent() = default;

AudioSourceComponent::~AudioSourceComponent() = default;


void AudioSourceComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	soundManager = &context.soundManager;
	textRenderer = &context.textRenderer;
	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	context.audioSys.Register(this);

#ifndef NDEBUG
	if (auto* animSet = owner->GetComponent<AnimSetComponent>())
	{
		ValidateAnimEvents(animSet->GetDesc());
	}
#endif
}

void AudioSourceComponent::OnHitDealt(const HitEvent& event)
{
	PlayHitSFX(hitDealtSFX);
}

void AudioSourceComponent::OnHitTaken(const HitEvent& event)
{
	PlayHitSFX(hitTakenSFX);
}

bool AudioSourceComponent::PlayOneShot(const std::string& name)
{
	if (!soundManager)
	{
		return false;
	}

	RemoveFinished();

	std::unique_ptr<DirectX::SoundEffectInstance> voice = soundManager->CreateVoice(name, volume);
	if (!voice)
	{
		return false;
	}

	if (oneShots.size() >= maxOneShots)
	{
		oneShots.erase(oneShots.begin());
	}

	voice->Play();
	oneShots.push_back({name, std::move(voice)});
	return true;
}

bool AudioSourceComponent::Play(const std::string& name, bool isLoop)
{
	if (!soundManager)
	{
		return false;
	}

	std::unique_ptr<DirectX::SoundEffectInstance> voice = soundManager->CreateVoice(name, volume);
	if (!voice)
	{
		return false;
	}

	Stop();
	mainVoice = std::move(voice);
	mainName = name;
	mainVoice->Play(isLoop);

	return true;
}

void AudioSourceComponent::Stop()
{
	if (mainVoice)
	{
		mainVoice->Stop();
		mainVoice.reset();
	}

	mainName.clear();
	mainAnimClip.clear();
}

void AudioSourceComponent::StopAll()
{
	Stop();
	oneShots.clear();
}

void AudioSourceComponent::ApplyAnimationEvents()
{
	if (!animator || !soundManager)
	{
		return;
	}

	for (const FiredAnimationEvent& event : animator->GetFiredEvents())
	{
		if (event.type == FiredEventType::INTERRUPTED)
		{
			if (!mainAnimClip.empty() && event.clipName == mainAnimClip)
			{
				Stop();
			}
			continue;
		}

		if (event.eventName == SFXEvents::stop)
		{
			if (event.clipName == mainAnimClip)
			{
				Stop();
			}
			continue;
		}

		if (!SFXEvents::TakesSoundName(event.eventName))
		{
			continue;
		}

		if (!soundManager->HasSFX(event.param))
		{
#ifndef NDEBUG
			textRenderer->Log("[Sound] %s %s @%.2f: '%s' is not an SFX in SoundData", owner->GetName().c_str(),
			                  event.clipName.c_str(), event.timeSec, event.param.c_str());
#endif
			continue;
		}

		if (event.eventName == SFXEvents::oneShot)
		{
			PlayOneShot(event.param);
		}
		else if (Play(event.param, event.eventName == SFXEvents::loop))
		{
			mainAnimClip = event.clipName;
		}
	}
}

bool AudioSourceComponent::IsPlaying() const
{
	return mainVoice && mainVoice->GetState() == DirectX::PLAYING;
}

size_t AudioSourceComponent::GetPlayingOneShotCount() const
{
	size_t count = 0;
	for (const OneShot& oneShot : oneShots)
	{
		if (oneShot.voice->GetState() == DirectX::PLAYING)
		{
			count += 1;
		}
	}

	return count;
}

void AudioSourceComponent::PlayHitSFX(const std::string& name)
{
	if (name.empty() || !soundManager)
	{
		return;
	}

	if (!soundManager->HasSFX(name))
	{
#ifndef NDEBUG
		textRenderer->Log("[Sound] %s: hit sound '%s' is not an SFX in SoundData", owner->GetName().c_str(), name.c_str());
#endif
		return;
	}

	PlayOneShot(name);
}

#ifndef NDEBUG
void AudioSourceComponent::ValidateAnimEvents(const AnimSetDesc& desc) const
{
	for (const AnimEventDesc& event : desc.events)
	{
		if (SFXEvents::TakesSoundName(event.event) && !soundManager->HasSFX(event.param))
		{
			textRenderer->Log("[Sound] %s animset: %s @%.2f %s '%s' is not an SFX in SoundData",
			                  owner->GetName().c_str(), event.clip.c_str(), event.timeSec, event.event.c_str(),
			                  event.param.c_str());
		}
	}
}
#endif

void AudioSourceComponent::RemoveFinished()
{
	std::erase_if(oneShots, [](const OneShot& oneShot)
	{
		return oneShot.voice->GetState() == DirectX::STOPPED;
	});
}
