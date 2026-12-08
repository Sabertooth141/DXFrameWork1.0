#pragma once
#include <DirectXMath.h>
#include <string>
#include <vector>

#include "MonoBehavior.h"

class VfxRenderer;
class HitVolumeComponent;
class SkeletalAnimatorComponent;

// one ribbon between two points on a bone, shown while a hit group is active
struct TrailDesc
{
	std::string name;
	std::string bone;
	std::string hitGroup; // lit while this group is active (+ tailSec), wind-up of leadSec lit retroactively
	DirectX::XMFLOAT3 baseLocal{}; // m, bone space
	DirectX::XMFLOAT3 tipLocal{};
	float lengthSec = 0.15f; // how much history the ribbon shows
	float leadSec = 0.03f;
	float tailSec = 0.05f;
	DirectX::XMFLOAT4 color{0.6f, 0.95f, 1.f, 0.9f};
	int subdivisions = 4; // Catmull-Rom steps between samples

	// optional: base / tip along a hit shape's a -> b instead of bone + baseLocal / tipLocal.
	// Looked up every sample, so the ribbon always spans the hitbox (editor edits follow)
	std::string hitShape;
	float baseU = 0.f; // 0 = a, 1 = b
	float tipU = 1.f;
};

struct TrailSample
{
	DirectX::XMFLOAT3 base{};
	DirectX::XMFLOAT3 tip{};
	float ageSec = 0.f; // animator-local time: freezes in hitstop
	bool isLit = false;
};

struct Trail
{
	TrailDesc desc;
	int node = -1;
	std::vector<TrailSample> samples; // oldest first
	float tailTimer = 0.f;
	bool wasOn = false;
	bool hasLoggedMissingShape = false;
};

class TrailComponent : public MonoBehavior
{
public:
	void AddTrail(const TrailDesc& desc);

	void Start() override;
	void LateUpdate(float deltaTime) override;

	void DrawVFX(VfxRenderer& vfxRenderer) const;

private:
	void Sample(Trail& trail, float localDeltaTime);
	bool ReadEndpoints(Trail& trail, DirectX::XMFLOAT3& outBase, DirectX::XMFLOAT3& outTip);
	void DrawTrail(VfxRenderer& vfxRenderer, const Trail& trail) const;

private:
	SkeletalAnimatorComponent* animator = nullptr;
	HitVolumeComponent* hitVolume = nullptr;
	std::vector<Trail> trails;
};
