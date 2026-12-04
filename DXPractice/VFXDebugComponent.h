#pragma once
#include <DirectXMath.h>

#include "MonoBehavior.h"

class ParticleSystem;

// VFX debug panel: flame presets (edited live), test breath, Copy as C++, hitbox glow toggle.
// One per scene: prefab "vfxDebug"
class VfxDebugComponent : public MonoBehavior
{
public:
	void Start() override;
	void LateUpdate(float deltaTime) override;

#ifndef NDEBUG
	void DrawDebugUI() override;
#endif

public:
	// test breath: from the left of the view, shooting to the right, in front of the camera
	float testDistance = 14.f; // m in front of the camera
	float testHeight = 2.5f; // m above the floor
	float testSpanHalf = 6.f; // m left of the view centre it starts
	float testPitchDeg = 0.f; // + = aimed down
	float testSweepDeg = 0.f; // left / right swing amplitude (fan)
	float testSweepHz = 0.8f;
	float testBreathSec = 0.6f;

private:
	void EmitTestBreath(float deltaTime);
	void ResetTestEmitter();

#ifndef NDEBUG
	void CopyPresetAsCpp() const;
#endif

private:
	ParticleSystem* particleSystem = nullptr;

	int selectedPreset = 0;
	bool isTestLooping = false;
	float testTimeLeftSec = 0.f;
	float testElapsedSec = 0.f;

	DirectX::XMFLOAT3 lastEmitPos{};
	bool hasLastEmitPos = false;

	// leftover part of a particle per layer (EmitLayerAlongPath)
	float coreCarry = 0.f;
	float bodyCarry = 0.f;
	float emberCarry = 0.f;
};