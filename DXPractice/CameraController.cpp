#include "CameraController.h"

#include <complex>

#include "GameContext.h"
#include "GameObject.h"
#include "Gamepad.h"
#include "InputSettings.h"
#include "Keyboard.h"
#include "Mouse.h"
#include "Scene.h"

void CameraController::Awake()
{
	MonoBehavior::Awake();

	cam = &owner->GetContext().cam3D;
}

void CameraController::Start()
{
	MonoBehavior::Start();

	yaw = cam->yaw;
	orbitPitch = std::clamp(-cam->pitch, DirectX::XMConvertToRadians(minPitchDeg), DirectX::XMConvertToRadians(maxPitchDeg));

	smoothedTarget = GetTargetPoint();
}

void CameraController::LateUpdate(float deltaTime)
{
	HandleOrbitInput(deltaTime);
	HandleZoomInput();

	// snap to target
	const GameContext& context = owner->GetContext();
	if (IsBindingDown(context.inputSettings.cameraSnapBinding, *keyboard, *mouse, context.gamepad))
	{
		StartSnapToTarget();
	}
	UpdateSnap(deltaTime);

	// lerp
	const DirectX::XMFLOAT3 target = GetTargetPoint();
	const float t = 1.f - std::exp(-followSpeed * deltaTime);
	smoothedTarget.x += (target.x - smoothedTarget.x) * t;
	smoothedTarget.y += (target.y - smoothedTarget.y) * t;
	smoothedTarget.z += (target.z - smoothedTarget.z) * t;

	ApplyToCamera();
}

void CameraController::ResetCamera()
{
	orbitPitch = 0.f;
	yaw = 0.f;
	distance = 4.5f;
}

void CameraController::HandleOrbitInput(float deltaTime)
{
	GameContext& context = owner->GetContext();
	const InputSettings& settings = context.inputSettings;
	const Mouse::RawDelta delta = mouse->ConsumeRawDelta();

	// alt frees the cursor (editor), only gates the mouse
	const bool isMouseOrbit = !keyboard->KeyIsPressed(VK_MENU);
	context.wantsCursorlock = isMouseOrbit;

	float yawDelta = 0.f;
	float pitchDelta = 0.f;

	// mouse is a distance per frame
	if (isMouseOrbit)
	{
		yawDelta += static_cast<float>(delta.x) * settings.mouseLookSens;
		pitchDelta += static_cast<float>(delta.y) * settings.mouseLookSens;
	}

	// stick is a rate, positive pitch looks down so stick up subtracts
	const auto& sticks = context.gamepad.GetState().thumbSticks;
	yawDelta += sticks.rightX * DirectX::XMConvertToRadians(settings.padLookYawDeg) * deltaTime;
	pitchDelta -= sticks.rightY * DirectX::XMConvertToRadians(settings.padLookPitchDeg) * deltaTime;

	if (yawDelta == 0.f && pitchDelta == 0.f)
	{
		return;
	}

	if (settings.isInvertY)
	{
		pitchDelta = -pitchDelta;
	}

	isSnapping = false;

	yaw = remainderf(yaw + yawDelta, DirectX::XM_2PI);

	orbitPitch = std::clamp(orbitPitch + pitchDelta,
	                        DirectX::XMConvertToRadians(minPitchDeg), DirectX::XMConvertToRadians(maxPitchDeg));
}

void CameraController::HandleZoomInput()
{
	while (const std::optional<Mouse::Event> event = mouse->Read())
	{
		if (event->GetType() == Mouse::Event::Type::WheelUp)
		{
			distance -= zoomStep;
		}
		else if (event->GetType() == Mouse::Event::Type::WheelDown)
		{
			distance += zoomStep;
		}
	}

	distance = std::clamp(distance, minDistance, maxDistance);
}

DirectX::XMFLOAT3 CameraController::GetTargetPoint() const
{
	const DirectX::XMFLOAT3 pos = owner->GetTransform()->GetPosition();
	return {pos.x, pos.y + heightOffset, pos.z};
}

void CameraController::ApplyToCamera() const
{
	cam->yaw = yaw;
	cam->pitch = -orbitPitch;

	// slides camera right for offset
	const DirectX::XMVECTOR lookTarget = DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&smoothedTarget),
	                                                          DirectX::XMVectorScale(cam->GetCamRight(), shoulderOffset));


	const DirectX::XMVECTOR forward = cam->GetCamForward();
	const DirectX::XMVECTOR pos = DirectX::XMVectorSubtract(lookTarget, DirectX::XMVectorScale(forward, distance));
	DirectX::XMStoreFloat3(&cam->pos, pos);
}

const GameObject* CameraController::FindTarget() const
{
	const Scene* currScene = owner->GetContext().currScene;
	if (!currScene)
	{
		return nullptr;
	}

	for (const auto& object : currScene->GetObjects())
	{
		if (object->GetTag() == ObjectTag::ENEMY && !currScene->IsPendingDestroy(object.get()))
		{
			return object.get();
		}
	}

	return nullptr;
}

void CameraController::StartSnapToTarget()
{
	const GameObject* target = FindTarget();
	if (!target)
	{
		return;
	}

	const DirectX::XMFLOAT3 from = owner->GetTransform()->GetPosition();
	const DirectX::XMFLOAT3 to = target->GetTransform()->GetPosition();
	const float dirX = to.x - from.x;
	const float dirZ = to.z - from.z;
	const float horizontalSq = dirX * dirX + dirZ * dirZ;

	if (horizontalSq < 1e-4f)
	{
		return;
	}
	snapYaw = atan2f(dirX, dirZ);

	const DirectX::XMFLOAT3 targetPoint = GetTargetPoint();
	const float dirY = (to.y + snapLookHeight) - targetPoint.y;
	// down -> positive y
	snapPitch = std::clamp(-atan2f(dirY, sqrtf(horizontalSq)),
	                       DirectX::XMConvertToRadians(minPitchDeg), DirectX::XMConvertToRadians(maxPitchDeg));
	isSnapping = true;
}

void CameraController::UpdateSnap(float deltaTime)
{
	if (!isSnapping)
	{
		return;
	}

	const float yawDiff = remainderf(snapYaw - yaw, DirectX::XM_2PI);
	const float pitchDiff = snapPitch - orbitPitch;

	const float endRad = DirectX::XMConvertToRadians(snapEndDeg);
	if (fabsf(yawDiff) < endRad && fabsf(pitchDiff) < endRad)
	{
		yaw = snapYaw;
		orbitPitch = snapPitch;
		isSnapping = false;
		return;
	}

	// lerp to target
	const float t = 1.f - std::exp(-snapSpeed * deltaTime);
	yaw = remainderf(yaw + yawDiff * t, DirectX::XM_2PI);
	orbitPitch += pitchDiff * t;
}

#ifndef NDEBUG
void CameraController::FrameDragon()
{
	const Scene* scene = owner->GetContext().currScene;
	if (!scene)
	{
		return;
	}

	for (const auto& object : scene->GetObjects())
	{
		if (object->GetPrefabName() != "dragon")
		{
			continue;
		}

		// look from behind the player toward the dragon
		const DirectX::XMFLOAT3 from = owner->GetTransform()->GetPosition();
		const DirectX::XMFLOAT3 to = object->GetTransform()->GetPosition();
		const float dirX = to.x - from.x;
		const float dirZ = to.z - from.z;
		if (dirX * dirX + dirZ * dirZ < 1e-4f)
		{
			return;
		}

		yaw = atan2f(dirX, dirZ);
		orbitPitch = DirectX::XMConvertToRadians(framePitchDeg);
		return;
	}
}
#endif
