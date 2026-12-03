#pragma once
#include <DirectXMath.h>
#include <vector>

#include "IComponent.h"

class SkeletalAnimatorComponent;
class DebugRenderer;

struct SpringParticle
{
	DirectX::XMFLOAT3 pos{};
	DirectX::XMFLOAT3 prevPos{};
	DirectX::XMFLOAT3 restPos{};
	DirectX::XMFLOAT3 prevRestPos{};
	DirectX::XMFLOAT3 renderPos{};
};

struct SpringChain
{
	int anchorNode = -1;
	std::vector<int> boneNodes;
	float tailLocalLength = 0.f;
	std::vector<SpringParticle> particles;
	std::vector<float> restLen;
};

class SpringBoneComponent : public IComponent
{
public:
	void OnAttach(GameContext& context) override;
	void Update(float deltaTime) override;

#ifndef NDEBUG
	void DrawDebug(DebugRenderer& debugRenderer) const;
#endif

public:
	// phyiscs fixed update
	float fixedStepSec = 1.f / 60.f;
	int maxStepsPerFrame = 3;
	int iterations = 2;
	float stiffness = 0.1f;
	float drag = 0.1f;
	float gravityScale = 1.f;

private:
	void BuildChain(const char* rootName);
	void ComputeRestPose(SpringChain& chain, DirectX::FXMMATRIX skeletonToWorld);
	static void ResetToRest(SpringChain& chain);
	void Step(SpringChain& chain, float restBlend);
	void WriteBack(SpringChain& chain, DirectX::FXMMATRIX worldToSkeleton, float alpha);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	std::vector<SpringChain> chains;
	float accumulatorSec = 0.f;
	bool hasStarted = false;
};
