#pragma once
#include <DirectXMath.h>

// grid floor parameters for PS b5: layout must match GridFloorCBuf in GridFloorPixelShader.hlsl
struct GridFloorData
{
	DirectX::XMFLOAT3 floorColor = { 0.041f, 0.079f, 0.156f };
	float minorCellSize = 1.f;

	DirectX::XMFLOAT3 lineColor = { 0.75f, 0.92f, 1.f }; // cool white, slight cyan
	float majorCellSize = 5.f;

	float minorLineWidth = 0.02f; // metres
	float majorLineWidth = 0.05f;
	float minorIntensity = 0.12f;
	float majorIntensity = 0.8f;

	// running pulses on major lines
	float pulseSpeed = 6.f;       // m/s
	float pulseLength = 3.f;      // m
	float pulseDensity = 0.3f;    // 0..1 fraction of major lines with a pulse
	float pulseIntensity = 1.f;

	// ring wave from the centre
	float ringPeriod = 6.f;       // s between rings
	float ringSpeed = 10.f;        // m/s
	float ringWidth = 2.4f;       // m
	float ringIntensity = 0.8f;

	// halo on major lines / boundary ring
	float glowWidth = 0.2f;      // m, exp falloff distance
	float glowIntensity = 0.5f;
	float boundaryRadius = 35.f;  // must match LocomotionComponent::arenaRadius
	float boundaryWidth = 0.08f;

	DirectX::XMFLOAT2 arenaCenterXZ = { 0.f, 0.f }; // must match LocomotionComponent::arenaCenterXZ
	float boundaryIntensity = 1.f;
	float pulseSpacing = 40.f;    // m between two pulses on the same line
};

static_assert(sizeof(GridFloorData) % 16 == 0, "GridFloorData: cbuffer size must be a multiple of 16 bytes");