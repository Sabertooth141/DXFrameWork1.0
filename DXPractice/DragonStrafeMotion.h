#pragma once
#include <cstdint>
#include <DirectXMath.h>

struct StrafeMotion
{
	enum class Phase : uint8_t
	{
		NONE,
		ACCEL,
		CRUISE,
		SLOWDOWN
	};

	void Begin(float inSpeed, float inForward, float inAccelSec, float inSlowdownSec); 
	void BeginSlowdown();
	void Reset();
	float Update(float deltaTime); 

	float GetSpeed() const
	{
		return currSpeed;
	}

	Phase GetPhase() const
	{
		return phase;
	}

	float GetSlowdownLeft() const;

	// sign is captured at Begin so a carried slowdown never reads another attk's option
	DirectX::XMFLOAT3 GetDir(float yaw) const
	{
		return { sinf(yaw) * forward, 0.f, cosf(yaw) * forward };
	}

private:
	Phase phase = Phase::NONE;
	float forward = 1.f;
	float accelSec = 0.15f;
	float slowdownSec = 0.6f;
	float cruiseSpeed = 0.f;
	float accelElapsed = 0.f;
	float slowdownStartSpeed = 0.f;
	float slowdownElapsed = 0.f;
	float currSpeed = 0.f;
};
