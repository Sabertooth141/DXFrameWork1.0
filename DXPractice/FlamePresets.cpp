#include "FlamePresets.h"

namespace
{
	std::vector<FlamePreset> BuildFlamePresets()
	{
		return {
			{
				.name = "breathLine",
				.speed = 43.2f,
				.emitIntervalSec = 0.05f,
				.sphereLifeSec = 0.85f,
				.sphereStartRadius = 1.f,
				.sphereEndRadius = 2.22f,
				.hitRadiusScale = 0.79f,
				.maxLinkLength = 3.f,
				.aimPitchDeg = 0.f,
				.core = {
					.shape = ParticleShape::DISC,
					.ratePerSec = 76.f,
					.speedScaleMin = 1.f,
					.speedScaleMax = 1.2f,
					.sideJitter = 0.68f,
					.spawnRadius = 0.f,
					.lifeMinSec = 0.12f,
					.lifeMaxSec = 0.5f,
					.sizeStart = 0.026f,
					.sizeEnd = 0.875f,
					.streakLengthSec = 0.f,
					.drag = 0.f,
					.gravity = -0.54f,
					.rotationSpeedMaxDeg = 180.f,
					.colorStart = {0.85f, 0.956329f, 1.f, 1.f},
					.colorMid = {0.620253f, 1.f, 0.995193f, 0.9f},
					.colorEnd = {1.f, 0.5f, 0.15f, 0.f},
					.colorMidT = 0.4f,
					.erosion = 0.78f,
					.floorFadeHeight = 1.26f,
					.floorSpread = 0.52f,
					.isFloorColliding = true,
				},
				.body = {
					.shape = ParticleShape::DISC,
					.ratePerSec = 60.f,
					.speedScaleMin = 0.85f,
					.speedScaleMax = 1.05f,
					.sideJitter = 0.79f,
					.spawnRadius = 0.13f,
					.lifeMinSec = 0.7f,
					.lifeMaxSec = 1.f,
					.sizeStart = 0.116f,
					.sizeEnd = 4.415f,
					.streakLengthSec = 0.f,
					.drag = 1.31f,
					.gravity = -0.95f,
					.rotationSpeedMaxDeg = 49.f,
					.colorStart = {0.53887f, 0.813385f, 0.941176f, 0.882353f},
					.colorMid = {0.0117647f, 1.f, 0.387044f, 0.862745f},
					.colorEnd = {0.4f, 0.05f, 0.02f, 0.f},
					.colorMidT = 0.3f,
					.erosion = 1.f,
					.floorFadeHeight = 0.5f,
					.floorSpread = 2.f,
					.isFloorColliding = true,
				},
				.embers = {
					.shape = ParticleShape::STREAK,
					.ratePerSec = 36.f,
					.speedScaleMin = 0.6f,
					.speedScaleMax = 1.f,
					.sideJitter = 10.f,
					.spawnRadius = 0.16f,
					.lifeMinSec = 0.4f,
					.lifeMaxSec = 0.8f,
					.sizeStart = 0.039f,
					.sizeEnd = 0.039f,
					.streakLengthSec = 0.014f,
					.drag = 2.34f,
					.gravity = -0.35f,
					.rotationSpeedMaxDeg = 0.f,
					.colorStart = {1.f, 0.973418f, 0.911392f, 1.f},
					.colorMid = {1.f, 0.689954f, 0.092827f, 1.f},
					.colorEnd = {1.f, 0.25f, 0.05f, 0.f},
					.colorMidT = 0.5f,
					.erosion = 0.29f,
					.floorFadeHeight = 0.5f,
					.floorSpread = 1.18f,
					.isFloorColliding = true,
				},
			},


		};
	}
}

std::vector<FlamePreset>& FlamePresets()
{
	static std::vector<FlamePreset> presets = BuildFlamePresets();
	return presets;
}

const FlamePreset* FindFlamePreset(std::string_view name)
{
	for (const FlamePreset& preset : FlamePresets())
	{
		if (name == preset.name)
		{
			return &preset;
		}
	}

	return nullptr;
}
