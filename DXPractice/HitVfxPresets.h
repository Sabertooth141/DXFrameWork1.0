#pragma once
#include <array>
#include <DirectXMath.h>

#include "HitVfxLevel.h"
#include "ParticleSystem.h"

// one hit's look (MH Wilds style): a straight textured slash along the swing, sparks + impact flash, lit dust off the target
struct HitVfxPreset
{
	const char* name = "";

	// slash: textured streaks along the swing, straddling the contact. Length = speed x slash.streakLengthSec:
	// drag shortens it (snap, then settle), sizeEnd < sizeStart thins it, the colour gradient fades it
	ParticleLayerDesc slash;
	int slashCount = 1;
	float slashSpeed = 30.f; // m/s
	float slashSpreadDeg = 5.f; // random tilt around the swing direction

	// sparks + the impact flash (flashRadius / flashLifeSec / flashSizeEndScale)
	BurstDesc sparks;

	// dust knocked off the target: lit puffs in a cone around the surface normal, leaning along the swing, settling
	ParticleLayerDesc dust;
	int dustCount = 5;
	float dustSpeed = 2.5f; // m/s
	float dustConeDeg = 50.f;
	float dustSwingBias = 0.5f; // cone axis = normal + swing x this (1 = 45 deg along the swing)

	float pushOut = 0.15f; // m out of the surface (slash + dust): start in front of the mesh, not inside it
};

// one per HitVfxLevel (index = level), built once and never resized: the VFX panel edits them live
std::array<HitVfxPreset, hitVfxLevelCount>& HitVfxPresets();
const HitVfxPreset& GetHitVfxPreset(HitVfxLevel level);

// slash + sparks + flash + dust for one hit. normal = out of the target, swingDir = blade movement (zero = unknown:
// fallbackSwingDir is used). Returns false when the fallback was used
bool SpawnHitVfx(ParticleSystem& particleSystem, const HitVfxPreset& preset, const DirectX::XMFLOAT3& contact,
                 const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& swingDir, const DirectX::XMFLOAT3& fallbackSwingDir);
