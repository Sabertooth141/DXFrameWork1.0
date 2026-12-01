#pragma once
#include "AudioSourceComponent.h"

class AudioSystem
{
public:
	void Register(AudioSourceComponent* source)
	{
		sources.push_back(source);
	}

	void Unregister(GameObject* object)
	{
		erase_if(sources, [object](const AudioSourceComponent* source)
		{
			return source->owner == object;
		});
	}

	void Update()
	{
		for (AudioSourceComponent* source : sources)
		{
			source->ApplyAnimationEvents();
			source->RemoveFinished();
		}
	}

	const std::vector<AudioSourceComponent*>& GetSources() const
	{
		return sources;
	}
 
private:
	std::vector<AudioSourceComponent*> sources;
};
