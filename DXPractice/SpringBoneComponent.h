#pragma once
#include <DirectXMath.h>
#include <vector>

#include "IComponent.h"

class SkeletalAnimatorComponent;
class DebugRenderer;

struct SpringRange
{
	float root = 0.f;
	float tip = 0.f;
};

struct SpringGroupDesc
{
	std::string name;
	SpringRange stiffness{ 0.1f, 0.1f }; // per step: share of the way back to the rest shape
	SpringRange drag{ 0.1f, 0.1f }; // per step: share of the velocity removed
	SpringRange gravity{ 1.f, 1.f }; // 1 = 9.8 m/s^2 down
	SpringRange radius{ 0.02f, 0.02f }; // world metres, collisions (SB3)
	SpringRange inertia{ 1.f, 1.f }; // share of the character's motion the cloth feels (SB5)
};

struct SpringChainDesc
{
	std::string rootBone;
	std::string groupName;
	float tailLen = 0.f;
};

struct SpringBoneDesc
{
	int iterations = 2;
	std::vector<SpringGroupDesc> groupDescs;
	std::vector<SpringChainDesc> chainDescs;
};

struct SpringParticle
{
	DirectX::XMFLOAT3 pos{};
	DirectX::XMFLOAT3 prevPos{};
	DirectX::XMFLOAT3 restPos{};
	DirectX::XMFLOAT3 prevRestPos{};
	DirectX::XMFLOAT3 renderPos{};

	// the group's values at this point of the chain, unused on the pinned root
	float stiffness = 0.f;
	float drag = 0.f;
	float gravityScale = 0.f;
	float radius = 0.f;
	float inertia = 1.f;
};

struct SpringChain
{
	int anchorNode = -1;
	int groupIndex = -1;
	std::vector<int> boneNodes;
	float tailLength = 0.f;
	std::vector<SpringParticle> particles;
	std::vector<float> restLen;
};

class SpringBoneComponent : public IComponent
{
public:
	void OnAttach(GameContext& context) override;
	void Update(float deltaTime) override;

	void LoadFile(const std::string& path);
	void Build(const SpringBoneDesc springBoneDesc);

	void ApplyGroupParams();

#ifndef NDEBUG
	void DrawDebug(DebugRenderer& debugRenderer) const;
#endif

public:
	// phyiscs fixed update
	float fixedStepSec = 1.f / 60.f;
	int maxStepsPerFrame = 3;

private:
	void BuildChain(const SpringChainDesc& desc, int groupIndex, std::vector<bool>& isSimulated);
	void ComputeRestPose(SpringChain& chain, DirectX::FXMMATRIX skeletonToWorld);
	static void ResetToRest(SpringChain& chain);
	void Step(SpringChain& chain, float restBlend);
	void WriteBack(SpringChain& chain, DirectX::FXMMATRIX worldToSkeleton, float alpha);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	std::vector<SpringGroupDesc> groups;
	std::vector<SpringChain> chains;
	int iterations = 2;
	float accumulatorSec = 0.f;
	bool hasStarted = false;
};
