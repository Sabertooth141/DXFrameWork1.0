#pragma once
#include "ParticleSystem.h"

struct FlamePreset
{
	const char* name = "";
	float speed = 24.f;

	// hit spine (FlameStream): one sphere every emitIntervalSec, flying on speed + body.drag
	float emitIntervalSec = 0.05f;
	float sphereLifeSec = 0.85f;
	float sphereStartRadius = 0.3f; // visible-fire radius at the mouth
	float sphereEndRadius = 1.8f; // ... at the end of its life (ease-out like the particle size)
	float hitRadiusScale = 0.75f; // hit radius = visible radius x this: never hit before the fire arrives
	float maxLinkLength = 3.f; // longer = something jumped (snap / teleport): no link
	float aimPitchDeg = 0.f; // extra downward aim on top of the head's direction
	float clipSpeedScale = 1.f;

	ParticleLayerDesc core; // center flame white hot
	ParticleLayerDesc body; // flame perimeters
	ParticleLayerDesc embers;

	// sparks thrown off by the burning body puffs (on when body.childRatePerSec > 0): they fly on with the fire,
	// then drift and swirl. ratePerSec unused (the puffs spawn them); sideJitter = random kick in any direction
	ParticleLayerDesc flameEmbers{
		.shape = ParticleShape::STREAK,
		.ratePerSec = 0.f,
		.speedScaleMin = 0.9f,
		.speedScaleMax = 1.1f,
		.sideJitter = 1.5f,
		.spawnRadius = 0.f,
		.lifeMinSec = 0.6f,
		.lifeMaxSec = 1.4f,
		.sizeStart = 0.035f,
		.sizeEnd = 0.015f,
		.streakLengthSec = 0.03f,
		.drag = 1.5f,
		.gravity = -1.5f,
		.rotationSpeedMaxDeg = 0.f,
		.colorStart = {1.f, 0.9f, 0.55f, 1.f},
		.colorMid = {1.f, 0.5f, 0.12f, 1.f},
		.colorEnd = {0.7f, 0.15f, 0.f, 0.f},
		.colorMidT = 0.35f,
		.erosion = 0.f,
		.floorFadeHeight = 0.43f,
		.floorSpread = 1.09f,
		.isFloorColliding = true,
		.atlasCellMin = vfxNoAtlasCell,
		.atlasCellMax = vfxNoAtlasCell,
		.turbulenceStrength = 14.f,
		.turbulenceScale = 1.2f,
		.childRatePerSec = 0.f,
		.childInheritVelocity = 0.9f,
		.childUntilAge01 = 0.6f,
		.childSpawnScale = 0.6f,
	};

	// soot / dust puffing out at the breath's start point (the mouth): its own layer on the mouth path like core / body /
	// embers. Low speed scale: leaves slower than the fire and stops after a few metres (drag), so it billows near the
	// mouth while the fire punches through. Lit DUST atlas, drawn solid: starts at alpha 0 so it fades in
	ParticleLayerDesc flameDust{
		.shape = ParticleShape::DISC,
		.ratePerSec = 0.f,
		.speedScaleMin = 0.15f,
		.speedScaleMax = 0.4f,
		.sideJitter = 2.5f,
		.spawnRadius = 0.3f,
		.lifeMinSec = 1.f,
		.lifeMaxSec = 1.8f,
		.sizeStart = 0.4f,
		.sizeEnd = 1.6f,
		.streakLengthSec = 0.f,
		.drag = 2.5f,
		.gravity = -0.4f, // negative: rises slowly with the heat
		.rotationSpeedMaxDeg = 40.f,
		.colorStart = {0.25f, 0.23f, 0.21f, 0.f}, // lit dust: rgb = albedo, a = opacity
		.colorMid = {0.22f, 0.2f, 0.18f, 0.55f},
		.colorEnd = {0.2f, 0.19f, 0.18f, 0.f},
		.colorMidT = 0.25f,
		.erosion = 0.4f,
		.floorFadeHeight = 0.3f,
		.floorSpread = 0.3f,
		.isFloorColliding = true,
		.atlas = VfxAtlasId::DUST,
		.atlasCellMin = 0, // round puffs only (11-15 = wisps)
		.atlasCellMax = 10,
		.turbulenceStrength = 6.f,
		.turbulenceScale = 1.5f,
	};
};

std::vector<FlamePreset>& FlamePresets();
// debug panel
const FlamePreset* FindFlamePreset(std::string_view name);
