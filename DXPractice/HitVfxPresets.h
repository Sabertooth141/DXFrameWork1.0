#pragma once
#include <array>
#include <DirectXMath.h>

#include "HitVfxLevel.h"
#include "ParticleSystem.h"

class Camera3D;

// one hit's look (MH style): one huge straight slash through the contact, sparks + impact flash, lit dust off the target
struct HitVfxPreset
{
	const char* name = "";

	// slash: one long straight line through the contact along the swing (flattened onto the screen), staying put:
	// snaps out (streakGrowSec), thins (sizeStart -> sizeEnd), fades. Both layers are fixed-length streaks
	// (streakLengthM) in the same direction: core = textured white-hot line, glow = soft wide halo in the slash colour
	ParticleLayerDesc slashCore;
	ParticleLayerDesc slashGlow;
	float slashDriftSpeed = 1.5f; // m/s along the slash: a slight slide (0 = frozen in place)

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
// the camera's right is used). The slash direction is flattened onto the screen plane. Returns false without a swing
bool SpawnHitVfx(ParticleSystem& particleSystem, const HitVfxPreset& preset, const DirectX::XMFLOAT3& contact,
	const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& swingDir, const Camera3D& cam);