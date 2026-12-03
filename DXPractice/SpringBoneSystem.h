#pragma once
#include <vector>

#include "SpringBoneComponent.h"
#include "GameObject.h"

class SpringBoneSystem
{
public:
	void Register(SpringBoneComponent* springBones)
	{
		components.push_back(springBones);
	}

	void Unregister(GameObject* object)
	{
		std::erase_if(components, [object](const SpringBoneComponent* springBones)
		{
			return springBones->owner == object;
		});
	}

	// after skeletalAnimationSystem.Update: needs this frame's animated pose
	void Update(float deltaTime)
	{
		for (auto* springBones : components)
		{
			springBones->Update(deltaTime);
		}
	}

private:
	std::vector<SpringBoneComponent*> components;
};
