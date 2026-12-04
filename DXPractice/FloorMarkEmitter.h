#pragma once
#include <string>
#include <vector>

#include "FrameData.h"
#include "MonoBehavior.h"
#include "ParticleSystem.h"

class SkeletalAnimatorComponent;

// fired by the marker "FloorMark <name>": a mark on the floor at the owner's feet + an optional dust ring
struct FloorMarkPreset
{
	std::string name;
	FloorMarkData mark; // centre / elapsed time set when fired
	int dustCount = 0; // 0 = no dust
	float dustSpeed = 8.f; // m/s outward
	float dustUpTiltDeg = 8.f;
	ParticleLayerDesc dust; // own colours, independent of the mark's
};

class FloorMarkEmitter : public MonoBehavior
{
public:
	void AddPreset(const FloorMarkPreset& preset);

	void Start() override;
	void LateUpdate(float deltaTime) override;

private:
	void Fire(const FloorMarkPreset& preset);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	std::vector<FloorMarkPreset> presets;
};