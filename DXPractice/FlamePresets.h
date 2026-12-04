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

	ParticleLayerDesc core; // center flame white hot
	ParticleLayerDesc body; // flame perimeters
	ParticleLayerDesc embers;
};

std::vector<FlamePreset>& FlamePresets();
// debug panel
const FlamePreset* FindFlamePreset(std::string_view name);

