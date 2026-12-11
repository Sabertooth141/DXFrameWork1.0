#pragma once
#include <DirectXMath.h>
#include <vector>

#include "MonoBehavior.h"

class ParticleSystem;
class HitVolumeComponent;
class SkeletalAnimatorComponent;
struct FlamePreset;

// one sphere of a breath's hit spine: flies straight from where it left the mouth, slowed by drag, grows with age
struct FlameSphere
{
	DirectX::XMFLOAT3 startPos{};
	DirectX::XMFLOAT3 startVel{};
	float ageSec = 0.f;
	uint32_t streamId = 0; // only spheres of the same breath are linked
	const FlamePreset* preset = nullptr; // table never resizes: pointer stays valid

	// recomputed every frame from the above
	DirectX::XMFLOAT3 pos{};
	float radius = 0.f; // visible-fire radius (hit = x preset->hitRadiusScale)
};

class FlameStream : public MonoBehavior
{
public:
	void OnAttach(GameContext& context) override;
	void Start() override;
	void LateUpdate(float deltaTime) override;

#ifndef NDEBUG
	void DrawDebugGizmos(DebugRenderer& debugRenderer) const override;
#endif

public:
	std::string hitGroupName = "breath";
	std::string mouthBone = "Tongue2"; // position: front of the mouth, follows the jaw
	std::string aimBone = "head"; // direction: steadier than the tongue
	DirectX::XMFLOAT3 mouthOffset{ 0.f, 0.f, 0.f }; // m, in mouthBone space
	DirectX::XMFLOAT3 aimLocalDir{ 0.35f, 0.f, -0.94f }; // in aimBone space (head -> Tongue2 in the bind pose)

private:
	void HandleMarkers();
	void StartEmitting(const FlamePreset* preset, const std::string& clipName);
	void StopEmitting(const char* reason);
	void ReadMouth(DirectX::XMFLOAT3& outPos, DirectX::XMFLOAT3& outAimDir) const;
	void AgeSpheres(float deltaTime);
	void EmitSpheres(float deltaTime, const DirectX::XMFLOAT3& mouthPos, const DirectX::XMFLOAT3& aimDir);
	void EmitParticles(float deltaTime, const DirectX::XMFLOAT3& mouthPos, const DirectX::XMFLOAT3& aimDir);
	void UpdateSphereShapes();
	void RebuildHitShapes(int groupIndex);
	void UpdateGroupActive(int groupIndex);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	HitVolumeComponent* hitVolume = nullptr;

	ParticleSystem* particles = nullptr;
	// leftover part of a particle per layer (EmitLayerAlongPath), reset per breath
	float coreCarry = 0.f;
	float bodyCarry = 0.f;
	float emberCarry = 0.f;
	float dustCarry = 0.f;

	int mouthNode = -1;
	int aimNode = -1;

	// current breath
	bool isEmitting = false;
	const FlamePreset* activePreset = nullptr;
	std::string breathClip;
	float emitTimer = 0.f; // time since the last sphere was due
	uint32_t currStreamId = 0;
	bool hasSlowedClip = false;
	float restoreClipSpeed = 1.f;
	float slowedClipSpeed = 1.f;

	// mouth last frame: spheres due between frames are placed / aimed in between
	DirectX::XMFLOAT3 lastMouthPos{};
	DirectX::XMFLOAT3 lastAimDir{ 0.f, 0.f, 1.f };
	bool hasLastMouth = false;

	std::vector<FlameSphere> spheres; // release order: neighbours are linked
	bool hasLoggedMissingGroup = false;
};

