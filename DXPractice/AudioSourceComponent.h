#pragma once
#include <memory>
#include <vector>

#include "IComponent.h"

struct AnimSetDesc;
class SkeletalAnimatorComponent;
class TextRenderer;
class SoundManager;

namespace DirectX
{
	class SoundEffectInstance;
}

namespace SFXEvents
{
	inline const std::string oneShot = "SFX"; // overlaps
	inline const std::string main = "SFXMain"; // one at a time
	inline const std::string loop = "SFXLoop";
	inline const std::string stop = "SFXStop";

	inline bool IsSoundEvent(const std::string& eventName)
	{
		return eventName == oneShot || eventName == main || eventName == loop || eventName == stop;
	}

	inline bool TakesSoundName(const std::string& eventName)
	{
		return eventName == oneShot || eventName == main || eventName == loop;
	}
}

class AudioSourceComponent : public IComponent
{
public:
	AudioSourceComponent();
	~AudioSourceComponent() override;

	void OnAttach(GameContext& context) override;
	void OnHitDealt(const HitEvent& event) override;
	void OnHitTaken(const HitEvent& event) override;

	bool PlayOneShot(const std::string& name);

	bool Play(const std::string& name, bool isLoop = false);
	void Stop();

	void StopAll();

	// for audio sys
	void ApplyAnimationEvents();
	void RemoveFinished();

	bool IsPlaying() const;

	const std::string& GetMainName() const
	{
		return mainName;
	}

	size_t GetPlayingOneShotCount() const;
	
public:
	float volume = 1.f;
	size_t maxOneShots = 8;

	std::string hitDealtSFX;
	std::string hitTakenSFX;
private:
	struct OneShot
	{
		std::string name;
		std::unique_ptr<DirectX::SoundEffectInstance> voice;
	};

	void PlayHitSFX(const std::string& name);

#ifndef NDEBUG
	void ValidateAnimEvents(const AnimSetDesc& desc) const;
#endif

private:
	SoundManager* soundManager = nullptr;
	TextRenderer* textRenderer = nullptr;
	SkeletalAnimatorComponent* animator = nullptr;

	std::unique_ptr<DirectX::SoundEffectInstance> mainVoice;
	std::string mainName;
	std::string mainAnimClip;
	std::vector<OneShot> oneShots;
};

