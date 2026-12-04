#pragma once
#include <DirectXMath.h>

struct Capsule3D
{
	DirectX::XMFLOAT3 centerA;
	DirectX::XMFLOAT3 centerB;
	float radius = 0.f;
};

// capsule whose radius changes linearly from radiusA (at centerA) to radiusB (at centerB).
// centerA == centerB and radiusA == radiusB = sphere. Flame-stream spheres and the links between them
struct TaperedCapsule3D
{
	DirectX::XMFLOAT3 centerA{};
	DirectX::XMFLOAT3 centerB{};
	float radiusA = 0.f;
	float radiusB = 0.f;
};

// closest points between axes
struct SegmentClosest3D
{
	DirectX::XMFLOAT3 pointAxisA;
	DirectX::XMFLOAT3 pointAxisB;
	float alongAxisA = 0.f;
	float alongAxisB = 0.f;
	float distSq = 0.f;
};

struct CapsuleContact3D
{
	bool isOverlap = false;

	DirectX::XMFLOAT3 closestOnA{};
	DirectX::XMFLOAT3 closestOnB{};

	DirectX::XMFLOAT3 normal{};
	float depth = 0.f;
	DirectX::XMFLOAT3 contactPoint{};
};

SegmentClosest3D ClosestPointsPerSegment(DirectX::FXMVECTOR startPtA, DirectX::FXMVECTOR endPtA,
                                         DirectX::FXMVECTOR startPtB, DirectX::GXMVECTOR endPtB);

CapsuleContact3D TestCapsuleVsCapsule(const Capsule3D& capA, const Capsule3D& capB);
// radius taken where the axes come closest: under-reports barely-touching overlaps when the taper is steep
CapsuleContact3D TestTaperedCapsuleVsCapsule(const TaperedCapsule3D& tapered, const Capsule3D& capsule);

bool ComputeHorizontalPushOut(const Capsule3D& mover, const Capsule3D& blocker, DirectX::XMFLOAT3& outPush);