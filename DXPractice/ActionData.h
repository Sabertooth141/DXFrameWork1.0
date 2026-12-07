#pragma once
#include <string>
#include <vector>

#include "CameraShakeLevel.h"

inline constexpr float useFadeTable = -1.f;

struct ActionDef
{
	const char* name;
	const char* clip;
	float fadeInSec = 0.1f; // val of useFadeTable = use animator fade table
	float rootMotionScale = 1.f;
	float playbackSpeed = 1.f;

	// this move's multiplier, on top of the attacker's base and the HitGroup body-part scale
	float damageScale = 1.f;
	float staggerScale = 1.f;

	float hitstopSec = 0.06f;

	CameraShakeLevel hitShake = CameraShakeLevel::LIGHT;
};

const std::vector<ActionDef>& PlayerActionData();
const std::vector<ActionDef>& DragonActionData();

inline const ActionDef* FindAction(const std::vector<ActionDef>& actions, std::string_view name)
{
	for (const ActionDef& action : actions)
	{
		if (name == action.name)
		{
			return &action;
		}
	}

	return nullptr;
}