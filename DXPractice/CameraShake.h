#pragma once
#include <array>
#include <DirectXMath.h>
#include <random>

#include "CameraShakeLevel.h"

class Camera3D;

class CameraShake
{
public:
	explicit CameraShake(Camera3D& cam);

	void AddShake(CameraShakeLevel level);
	// for dragon pos based , shake decreases from pos
	void AddShake(CameraShakeLevel level, DirectX::XMFLOAT3 worldPos);

	void Update(float deltaTime);

	void Reset();

	float GetTrauma() const
	{
		return trauma;
	}

private:
	enum Axis
	{
		YAW,
		PITCH,
		RIGHT,
		UP,
		AXIS_COUNT
	};

	static float PresetTrauma(CameraShakeLevel level);

	void AddTrauma(float amount);
	void RandomizePhases();
	float Noise(Axis axis) const;
	void ApplyToCamera();

private:
	static constexpr float lightTrauma = 0.3f;
	static constexpr float mediumTrauma = 0.4f;
	static constexpr float heavyTrauma = 0.5f;
	static constexpr float xHeavyTrauma = 0.7f;
	static constexpr float fullTrauma = 0.9f;

	// at trauma 1
	static constexpr float maxRotationDeg = 1.8f;
	static constexpr float maxOffset = 0.1f;

	static constexpr float decayPerSec = 1.f;

	// full shake up to falloffStartDist, none from falloffEndDist
	static constexpr float falloffStartDist = 10.f;
	static constexpr float falloffEndDist = 30.f;

	// a few sines per axis; uneven ratios so the sum does not visibly repeat
	static constexpr float frequencyHz = 10.f;
	static constexpr int waveCount = 3;
	static constexpr std::array<float, waveCount> waveFreqScales{ 0.62f, 1.f, 1.31f };

	Camera3D& cam;

	float trauma = 0.f;
	float noiseTimeSec = 0.f;
	std::array<std::array<float, waveCount>, AXIS_COUNT> phases{};

	std::mt19937 rng{ std::random_device{}() };
};

