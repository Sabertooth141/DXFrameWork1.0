#pragma once
#include <algorithm>
#include <DirectXMath.h>

class Camera3D
{
public:
	DirectX::XMMATRIX GetView() const
	{
		// no changing actual cam position only view matrix
		const float viewYaw = yaw + shakeYaw;
		const float viewPitch = pitch + shakePitch;
		const DirectX::XMVECTOR forward = ForwardFrom(viewYaw, viewPitch);
		const DirectX::XMVECTOR right = RightFrom(viewYaw);
		const DirectX::XMVECTOR up = DirectX::XMVector3Cross(forward, right);

		DirectX::XMVECTOR eye = DirectX::XMLoadFloat3(&pos);
		eye = DirectX::XMVectorAdd(eye, DirectX::XMVectorScale(right, shakeOffset.x));
		eye = DirectX::XMVectorAdd(eye, DirectX::XMVectorScale(up, shakeOffset.y));

		return DirectX::XMMatrixLookToLH(eye, forward, { 0.f, 1.f, 0.f });
	}

	DirectX::XMVECTOR GetCamForward() const
	{
		return DirectX::XMVectorSet(cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw), 0.f);
	}

	DirectX::XMVECTOR GetCamRight() const
	{
		return DirectX::XMVectorSet(cosf(yaw), 0.f, -sinf(yaw), 0.f);
	}

	void Rotate(float dYaw, float dPitch)
	{
		yaw += dYaw;
		pitch = std::clamp(pitch + dPitch, -1.5f, 1.5f); // plus minus 86
	}

private:
	static DirectX::XMVECTOR ForwardFrom(float inYaw, float inPitch)
	{
		return DirectX::XMVectorSet(cosf(inPitch) * sinf(inYaw), sinf(inPitch), cosf(inPitch) * cosf(inYaw), 0.f);
	}

	static DirectX::XMVECTOR RightFrom(float inYaw)
	{
		return DirectX::XMVectorSet(cosf(inYaw), 0.f, -sinf(inYaw), 0.f);
	}

public:
	DirectX::XMFLOAT3 pos = {0.f, 2.f, -8.f};
	float yaw = 0.f;
	float pitch = 0.f;

	DirectX::XMFLOAT2 shakeOffset = {0.f, 0.f};
	float shakeYaw = 0.f;
	float shakePitch = 0.f;
};
