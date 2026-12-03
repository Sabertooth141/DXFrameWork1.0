#pragma once
#include <string>
class SpringBoneComponent;
class GameObject;

// Inspector section for SpringBoneComponent: group tuning, chain tails, colliders, save / revert / reset
class SpringBoneInspector
{
public:
	void Draw(GameObject& object, SpringBoneComponent& springBones);

private:
	const GameObject* currObject = nullptr; // selection resets when this changes
	int selectedCollider = -1;
	char boneFilter[64] = {};
	std::string message;
	bool isMessageOk = true;
};
