#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "DragonPerception.h"

// bitmask conversion for attk options
constexpr uint8_t ToSectorBit(DirSector sector)
{
	return static_cast<uint8_t>(1u << static_cast<uint8_t>(sector));
}

constexpr uint8_t sectorFront = ToSectorBit(DirSector::FRONT);
constexpr uint8_t sectorLeft = ToSectorBit(DirSector::LEFT);
constexpr uint8_t sectorRight = ToSectorBit(DirSector::RIGHT);
constexpr uint8_t sectorBack = ToSectorBit(DirSector::BACK);

constexpr uint8_t ToPhaseBit(int phase)
{
	return static_cast<uint8_t>(1u << (phase - 1));
}

constexpr uint8_t phaseAll = ToPhaseBit(1) | ToPhaseBit(2);


struct AttackMotion
{
	std::string startEvent;
	std::string endEvent;

	float speed = 0.f;
	float forward = 1.f; // 1 = forward; -1 = backward
	float accelSec = 0.15f;
	float slowdownSec = 0.6f;

	float checkDist = 0.f;

	bool IsActive() const
	{
		return speed > 0.f && !startEvent.empty();
	}
};

struct AttackOption
{
	std::string name;
	std::string action;

	int priority = 0; // higher = more priority
	float cooldownSec = 0.f;
	float startTimeSec = 0.f;

	// filters
	float minRange = 0.f;
	float maxRange = 0.f;
	uint8_t sectors = sectorFront;
	uint8_t phases = phaseAll;
	bool isBackOff = false;

	float trackSpeedDeg = 0.f;
	float recoverSec = 1.f;
	float whiffRecoverSec = 1.5f;
	std::string hitboxGroup;

	AttackMotion attackMotion;

	// for combo
	std::vector<std::string> followUps;
	bool isOpener = true; // false = followup
	bool isLinkedFollowUp = false;
};

const std::vector<AttackOption>& DragonAttackData();
