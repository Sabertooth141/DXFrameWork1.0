#pragma once
#include <DirectXMath.h>

struct FrameData
{
	float time = 0.f;
	float fogStart = 25.f;
	float fogEnd = 70.f;
	float padding0 = 0.f;

	DirectX::XMFLOAT3 fogColor = {0.04f, 0.05f, 0.07f};
	float padding1 = 0.f;

	DirectX::XMFLOAT2 eventRingCenterXZ = {0.f, 0.f};
	float eventRingStartTime = -1.f;
	float padding2 = 0.f;
};

static_assert(sizeof(FrameData) % 16 == 0, "FrameData: cbuffer size must be a multiple of 16 bytes");
