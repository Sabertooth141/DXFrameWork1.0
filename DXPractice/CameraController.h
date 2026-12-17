#pragma once
#include "MonoBehavior.h"

class Camera3D;

class CameraController : public MonoBehavior
{
public:
	void Awake() override;
	void Start() override;
	void LateUpdate(float deltaTime) override;

	void ResetCamera();

private:
	void HandleOrbitInput(float deltaTime);
	void HandleZoomInput();
	DirectX::XMFLOAT3 GetTargetPoint() const;
	void ApplyToCamera() const;

	const GameObject* FindTarget() const;
	void StartSnapToTarget();
	void UpdateSnap(float deltaTime);

#ifndef NDEBUG
	void FrameDragon();
#endif

public:
	// target
	float heightOffset = 1.5f;
	float followSpeed = 10.f;
	float shoulderOffset = 0.5f;

	// orbit
	float minPitchDeg = -10.f;
	float maxPitchDeg = 60.f;

	// zoom
	float distance = 4.5f;
	float minDistance = 0.f;
	float maxDistance = 7.f;
	float zoomStep = 1.f;

	// snap to target
	float snapLookHeight = 2.5f;
	float snapSpeed = 15.f;
	float snapEndDeg = 0.5f;

#ifndef NDEBUG
	float framePitchDeg = 15.f;
#endif

private:
	Camera3D* cam = nullptr;

	float yaw = 0.f;
	float orbitPitch = 0.f;
	DirectX::XMFLOAT3 smoothedTarget{};

	bool isSnapping = false;
	float snapYaw = 0.f;
	float snapPitch = 0.f;
};
