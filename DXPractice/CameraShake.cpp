#include "CameraShake.h"

#include "Camera3D.h"

CameraShake::CameraShake(Camera3D& cam) : cam(cam)
{
	RandomizePhases();
}

void CameraShake::AddShake(CameraShakeLevel level)
{
	AddTrauma(PresetTrauma(level));
}

void CameraShake::AddShake(CameraShakeLevel level, DirectX::XMFLOAT3 worldPos)
{
	// cam pos with no shake
	const DirectX::XMVECTOR toSource = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&worldPos),
	                                                             DirectX::XMLoadFloat3(&cam.pos));

	const float distance = DirectX::XMVectorGetX(DirectX::XMVector3Length(toSource));

	const float t = std::clamp((distance - falloffStartDist) / (falloffEndDist - falloffStartDist), 0.f, 1.f);
	AddTrauma(PresetTrauma(level) * (1.f - t));
}

void CameraShake::Update(float deltaTime)
{
	if (trauma <= 0.f)
	{
		return;
	}

	noiseTimeSec += deltaTime;
	trauma = std::max(trauma - decayPerSec * deltaTime, 0.f);
	ApplyToCamera();
}

void CameraShake::Reset()
{
	trauma = 0.f;
	noiseTimeSec = 0.f;

	cam.shakeYaw = 0.f;
	cam.shakePitch = 0.f;
	cam.shakeOffset = { 0.f, 0.f };
}

float CameraShake::PresetTrauma(CameraShakeLevel level)
{
	switch (level)
	{
	case CameraShakeLevel::LIGHT:
		return lightTrauma;
	case CameraShakeLevel::MEDIUM:
		return mediumTrauma;
	case CameraShakeLevel::HEAVY:
		return heavyTrauma;
	case CameraShakeLevel::XHEAVY:
		return xHeavyTrauma;
	case CameraShakeLevel::FULL:
		return fullTrauma;
	}

	assert(false && "unhandled CameraShakeLevel");
	return 0.f;
}

void CameraShake::AddTrauma(float amount)
{
	if (amount <= 0.f)
	{
		return;
	}

	if (trauma <= 0.f)
	{
		RandomizePhases();
		noiseTimeSec = 0.f;
	}

	trauma = std::min(std::max(trauma, amount), 1.f);
}

void CameraShake::RandomizePhases()
{
	std::uniform_real_distribution<float> dist(0.f, DirectX::XM_2PI);

	for (std::array<float, waveCount>& axisPhases : phases)
	{
		for (float& phase : axisPhases)
		{
			phase = dist(rng);
		}
	}
}

float CameraShake::Noise(Axis axis) const
{
	float sum = 0.f;
	for (int i = 0; i < waveCount; i++)
	{
		sum += sinf(DirectX::XM_2PI * frequencyHz * waveFreqScales[i] * noiseTimeSec + phases[axis][i]);
	}

	return sum / static_cast<float>(waveCount);
}

void CameraShake::ApplyToCamera()
{
	const float strength = trauma * trauma;
	const float maxRotationRad = DirectX::XMConvertToRadians(maxRotationDeg);

	cam.shakeYaw = maxRotationRad * strength * Noise(YAW);
	cam.shakePitch = maxRotationRad * strength * Noise(PITCH);
	cam.shakeOffset = { maxOffset * strength * Noise(RIGHT), maxOffset * strength * Noise(UP) };
}
