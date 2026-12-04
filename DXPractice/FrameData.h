#pragma once
#include <DirectXMath.h>

enum class FloorMarkType : int32_t
{
	RING = 0,
	RIPPLE = 1,
	SCORCH = 2,
};

// one mark on the grid floor: 3 rows of 16 bytes, same order as FloorMark in FrameData.hlsli
struct FloorMarkData
{
	DirectX::XMFLOAT2 centerXZ{0.f, 0.f};
	float elapsedSec = -1.f; // game time since it started, < 0 = free slot
	float durationSec = 1.f;

	DirectX::XMFLOAT3 color{0.35f, 0.9f, 1.f};
	float radius = 10.f; // m, final radius

	FloorMarkType type = FloorMarkType::RING;
	float width = 0.8f; // m
	float intensity = 1.f;
	float floorMarkPadding0 = 0.f;
};

static_assert(sizeof(FloorMarkData) == 48, "FloorMarkData: must match FloorMark in FrameData.hlsli");

constexpr int maxFloorMarks = 8; // = FrameData.hlsli

struct FrameData
{
	float time = 0.f;
	float fogStart = 30.f;
	float fogEnd = 70.f;
	float padding0 = 0.f;

	DirectX::XMFLOAT3 fogColor = {0.191f, 0.233f, 0.316f};
	float padding1 = 0.f;

	FloorMarkData floorMarks[maxFloorMarks]{};
};

static_assert(sizeof(FrameData) % 16 == 0, "FrameData: cbuffer size must be a multiple of 16 bytes");
