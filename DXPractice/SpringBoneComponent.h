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
	SpringRange stiffness{1.f, 1.f}; // per step: share of the way back to the rest shape
	SpringRange drag{0.1f, 0.1f}; // per step: share of the velocity removed
	SpringRange gravity{1.f, 1.f}; // 1 = 9.8 m/s^2 down
	SpringRange radius{0.02f, 0.02f}; // world metres, collisions
	SpringRange inertia{1.f, 1.f}; // share of the character's motion the cloth feels
	SpringRange maxAngle{ 180.f, 180.f };
};

struct SpringChainDesc
{
	std::string rootBone;
	std::string groupName;
	float tailLen = 0.f;
};

struct SpringColliderDesc
{
	std::string name;
	std::string boneName;
	DirectX::XMFLOAT3 localCenterA{};
	DirectX::XMFLOAT3 localCenterB{};
	float radius = 0.05f;
	std::vector<std::string> groupNames;
};

struct SpringBoneDesc
{
	int iterations = 2;
	std::vector<SpringGroupDesc> groupDescs;
	std::vector<SpringChainDesc> chainDescs;
	std::vector<SpringColliderDesc> colliderDescs;
};

struct SpringCollider
{
	SpringColliderDesc desc;
	int boneNode = -1;
	int descIndex = -1;
	DirectX::XMFLOAT3 worldA{};
	DirectX::XMFLOAT3 worldB{};
};

struct SpringParticle
{
	DirectX::XMFLOAT3 pos{};
	DirectX::XMFLOAT3 prevPos{};
	DirectX::XMFLOAT3 restPos{};
	DirectX::XMFLOAT3 prevRestPos{};
	DirectX::XMFLOAT3 renderPos{};

	// the groups values at this point of the chain
	float stiffness = 0.f;
	float drag = 0.f;
	float gravityScale = 0.f;
	float radius = 0.f;
	float inertia = 1.f;

	float maxAngleCos = -1.f;
};

struct SpringChain
{
	int anchorNode = -1;
	int groupIndex = -1;
	int descIndex = -1;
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
	void Build(const SpringBoneDesc& springBoneDesc);

	void ApplyGroupParams();

	const SpringBoneDesc& GetDesc() const
	{
		return desc;
	}

	void SetIterations(int inIterations);
	void SetGroup(int groupIndex, const SpringGroupDesc& group);
	void SetChainTail(int chainDescIndex, float tailLen);
	void SetColliders(const std::vector<SpringColliderDesc>& colliderDescs); // add / edit / remove
	bool IsChainLoaded(int chainDescIndex) const;
	bool IsColliderLoaded(int colliderDescIndex) const;

	// back to the animated pose, settled on the next tick
	void ResetSim();

	bool ReloadFile(std::string& outMessage);
	bool SaveFile(std::string& outMessage) const;

	const std::string& GetDataPath() const
	{
		return dataPath;
	}

	const std::string& GetLoadMessage() const
	{
		return loadMessage;
	}

#ifndef NDEBUG
	void DrawDebug(DebugRenderer& debugRenderer, bool isShowingAll) const;
#endif

public:
	// phyiscs fixed update
	float fixedStepSec = 1.f / 60.f;
	int maxStepsPerFrame = 3;
	int settleSteps = 60;
	float maxSpeed = 60;
	float teleportDistance = 1.f;

	// debug drawing, toggled in the inspector (F2 shows everything)
	bool isDrawingParticles = false;
	bool isDrawingRest = false;
	bool isDrawingColliders = false;
	int highlightedCollider = -1; // desc index, drawn in white

private:
	void BuildChain(const SpringChainDesc& chainDesc, int chainDescIndex, int groupIndex, std::vector<bool>& isSimulated);
	void BuildColliders();
	void ComputeRestPose(SpringChain& chain, DirectX::FXMMATRIX skeletonToWorld);
	void ComputeColliderEnds(const SpringCollider& collider, DirectX::XMFLOAT3& outA, DirectX::XMFLOAT3& outB) const;
	void UpdateColliders();
	static void ResetToRest(SpringChain& chain);
	void Step(SpringChain& chain, float restBlend);
	void ClampToRestCone(SpringChain& chain, float restBlend) const;
	void Collide(SpringChain& chain) const;
	void WriteBack(SpringChain& chain, DirectX::FXMMATRIX worldToSkeleton, float alpha);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	SpringBoneDesc desc; // the file's content, skipped entries included (what Save writes)
	std::vector<SpringChain> chains;
	std::vector<SpringCollider> colliders;
	std::vector<std::vector<int>> groupColliders;
	int iterations = 2;
	std::string dataPath;
	std::string loadMessage;
	bool isFileBroken = false; // the file exists but did not parse: Save would wipe it
	float accumulatorSec = 0.f;
	bool hasStarted = false;
	DirectX::XMFLOAT4X4 prevOwnerWorld{};
};
