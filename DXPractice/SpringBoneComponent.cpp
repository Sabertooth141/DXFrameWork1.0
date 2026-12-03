#include "SpringBoneComponent.h"

#include <cmath>

#include "DebugRenderer.h"
#include "GameContext.h"
#include "GameObject.h"
#include "SkeletalAnimatorComponent.h"
#include "Skeleton.h"
#include "SpringBoneSystem.h"

namespace
{
	constexpr float gravityAccel = 9.8f; // m/s^2, world space is metres
	constexpr float minLength = 1e-6f;

	DirectX::XMVECTOR BlendedRest(const SpringParticle& particle, float restBlend)
	{
		return DirectX::XMVectorLerp(DirectX::XMLoadFloat3(&particle.prevRestPos),
		                             DirectX::XMLoadFloat3(&particle.restPos), restBlend);
	}

	// shortest rotation turning unit direction from onto unit direction to (row vectors: v * M)
	DirectX::XMMATRIX RotationBetween(DirectX::FXMVECTOR from, DirectX::FXMVECTOR to)
	{
		const float cosAngle = DirectX::XMVectorGetX(DirectX::XMVector3Dot(from, to));
		if (cosAngle > 0.99999f)
		{
			return DirectX::XMMatrixIdentity();
		}

		DirectX::XMVECTOR axis = DirectX::XMVector3Cross(from, to);
		if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(axis)) < minLength)
		{
			// opposite directions: any axis perpendicular to from works
			axis = DirectX::XMVector3Cross(from, DirectX::XMVectorSet(1.f, 0.f, 0.f, 0.f));
			if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(axis)) < minLength)
			{
				axis = DirectX::XMVector3Cross(from, DirectX::XMVectorSet(0.f, 1.f, 0.f, 0.f));
			}
		}

		const float angle = std::acos((std::max)(-1.f, (std::min)(1.f, cosAngle)));
		return DirectX::XMMatrixRotationAxis(DirectX::XMVector3Normalize(axis), angle);
	}
}

void SpringBoneComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	assert(animator && "SpringBoneComponent needs a SkeletalAnimatorComponent");

	BuildChain("hair_L_008");
	context.springBoneSys.Register(this);
}

void SpringBoneComponent::Update(float deltaTime)
{
	if (chains.empty())
	{
		return;
	}

	const float simDeltaSec = deltaTime * animator->GetTimeScale() * animator->GetHitstopScale();

	DirectX::XMMATRIX skeletonToWorld = animator->GetSkeletonToWorld();
	for (SpringChain& chain : chains)
	{
		ComputeRestPose(chain, skeletonToWorld);
	}

	if (!hasStarted)
	{
		hasStarted = true;
		for (SpringChain& chain : chains)
		{
			ResetToRest(chain);
		}
	}

	accumulatorSec += simDeltaSec;
	int stepCount = static_cast<int>(accumulatorSec / fixedStepSec);
	if (stepCount > maxStepsPerFrame)
	{
		stepCount = maxStepsPerFrame;
		accumulatorSec = 0;
	}
	else
	{
		accumulatorSec -= static_cast<float>(stepCount) * fixedStepSec;
	}

	for (SpringChain& chain : chains)
	{
		for (int step = 0; step < stepCount; step++)
		{
			Step(chain, static_cast<float>(step + 1) / static_cast<float>(stepCount));
		}
	}

	const float alpha = accumulatorSec / fixedStepSec;
	const DirectX::XMMATRIX worldToSkeleton = DirectX::XMMatrixInverse(nullptr, skeletonToWorld);
	for (SpringChain& chain : chains)
	{
		WriteBack(chain, worldToSkeleton, alpha);
	}

	animator->RebuildPalette();
}

#ifndef NDEBUG
void SpringBoneComponent::DrawDebug(DebugRenderer& debugRenderer) const
{
	// edit mode: never ticked, nothing to show
	if (!hasStarted)
	{
		return;
	}

	const float particleRadius = 0.015f;
	const DirectX::XMFLOAT4 simColor{ 1.f, 0.85f, 0.f, 1.f };
	const DirectX::XMFLOAT4 pinnedColor{ 0.f, 1.f, 1.f, 1.f };
	const DirectX::XMFLOAT4 restColor{ 0.5f, 0.5f, 0.5f, 1.f };

	for (const SpringChain& chain : chains)
	{
		for (size_t i = 0; i < chain.particles.size(); i++)
		{
			const SpringParticle& particle = chain.particles[i];
			if (i > 0)
			{
				const SpringParticle& parent = chain.particles[i - 1];
				debugRenderer.DrawLine3D(parent.restPos, particle.restPos, restColor);
				debugRenderer.DrawLine3D(parent.renderPos, particle.renderPos, simColor);
			}

			debugRenderer.DrawSphere3D(particle.renderPos, particleRadius, (i == 0) ? pinnedColor : simColor);
		}
	}
}
#endif

void SpringBoneComponent::BuildChain(const char* rootName)
{
	const Skeleton& skeleton = animator->GetSkeleton();
	const int rootNode = animator->FindNodeIndex(rootName);
	if (rootNode < 0 || skeleton.nodes[rootNode].parent < 0)
	{
#ifndef NDEBUG
		OutputDebugStringA(("[SpringBone] unknown or parentless root bone: " + std::string(rootName) + "\n").c_str());
#endif
		return;
	}

	SpringChain chain;
	chain.anchorNode = skeleton.nodes[rootNode].parent;

	int node = rootNode;
	while (node >= 0)
	{
		chain.boneNodes.push_back(node);

		int child = -1;
		for (int i = node + 1; i < static_cast<int>(skeleton.nodes.size()); i++)
		{
			if (skeleton.nodes[i].parent == node)
			{
				child = i;
				break;
			}
		}

		node = child;
	}

	const int leaf = chain.boneNodes.back();
	chain.tailLocalLength = DirectX::XMVectorGetX(DirectX::XMVector3Length(DirectX::XMLoadFloat3(&skeleton.nodes[leaf].bindTRS.translation)));

	chain.particles.resize(chain.boneNodes.size() + 1);
	chain.restLen.resize(chain.boneNodes.size());
	chains.push_back(std::move(chain));
}

void SpringBoneComponent::ComputeRestPose(SpringChain& chain, DirectX::FXMMATRIX skeletonToWorld)
{
	using namespace DirectX;

	// anchor global x animated locals: never reads a global this component wrote
	XMMATRIX global = XMLoadFloat4x4(&animator->GetGlobalMatrix(chain.anchorNode));
	const size_t boneCount = chain.boneNodes.size();

	for (size_t i = 0; i < boneCount; i++)
	{
		global = XMLoadFloat4x4(&animator->GetLocalMatrix(chain.boneNodes[i])) * global;

		SpringParticle& particle = chain.particles[i];
		particle.prevRestPos = particle.restPos;
		XMStoreFloat3(&particle.restPos, XMVector3Transform(global.r[3], skeletonToWorld));
	}

	SpringParticle& tail = chain.particles[boneCount];
	tail.prevRestPos = tail.restPos;
	const XMVECTOR tailLocal = XMVectorSet(0.f, chain.tailLocalLength, 0.f, 1.f);
	XMStoreFloat3(&tail.restPos, XMVector3Transform(tailLocal, global * skeletonToWorld));

	// measured in world each frame
	for (size_t i = 0; i < boneCount; i++)
	{
		const XMVECTOR bone = XMLoadFloat3(&chain.particles[i + 1].restPos) - XMLoadFloat3(&chain.particles[i].restPos);
		chain.restLen[i] = XMVectorGetX(XMVector3Length(bone));
	}
}

void SpringBoneComponent::ResetToRest(SpringChain& chain)
{
	for (SpringParticle& particle : chain.particles)
	{
		particle.pos = particle.restPos;
		particle.prevPos = particle.restPos;
		particle.prevRestPos = particle.restPos;
		particle.renderPos = particle.restPos;
	}
}

void SpringBoneComponent::Step(SpringChain& chain, float restBlend)
{
	using namespace DirectX;

	std::vector<SpringParticle>& particles = chain.particles;
	const XMVECTOR gravityMove = XMVectorSet(0.f, -gravityAccel * gravityScale * fixedStepSec * fixedStepSec, 0.f, 0.f);

	XMStoreFloat3(&particles[0].pos, BlendedRest(particles[0], restBlend));
	particles[0].prevPos = particles[0].pos;

	for (size_t i = 1; i < particles.size(); i++)
	{
		SpringParticle& particle = particles[i];
		const XMVECTOR pos = XMLoadFloat3(&particle.pos);

		// verlet: last step's motion minus drag, plus gravity
		const XMVECTOR velocity = (pos - XMLoadFloat3(&particle.prevPos)) * (1.f - drag);
		XMVECTOR newPos = pos + velocity + gravityMove;

		// stiffness: toward the rest shape, measured from the parent particle
		const XMVECTOR restBone = BlendedRest(particle, restBlend) - BlendedRest(particles[i - 1], restBlend);
		const XMVECTOR target = XMLoadFloat3(&particles[i - 1].pos) + restBone;
		newPos += (target - newPos) * stiffness;

		particle.prevPos = particle.pos;
		XMStoreFloat3(&particle.pos, newPos);
	}

	// length adjustment
	for (int iteration = 0; iteration < iterations; iteration++)
	{
		for (size_t i = 1; i < particles.size(); i++)
		{
			const XMVECTOR parentPos = XMLoadFloat3(&particles[i - 1].pos);
			const XMVECTOR offset = XMLoadFloat3(&particles[i].pos) - parentPos;
			const float length = XMVectorGetX(XMVector3Length(offset));
			if (length < minLength)
			{
				continue;
			}

			XMStoreFloat3(&particles[i].pos, parentPos + offset * (chain.restLen[i - 1] / length));
		}
	}
}

void SpringBoneComponent::WriteBack(SpringChain& chain, DirectX::FXMMATRIX worldToSkeleton, float alpha)
{
	using namespace DirectX;

	const size_t boneCount = chain.boneNodes.size();

	// between the last two steps, so high frame rates don't move in 60 Hz jumps
	chain.particles[0].renderPos = chain.particles[0].restPos;
	for (size_t i = 1; i <= boneCount; i++)
	{
		SpringParticle& particle = chain.particles[i];
		XMStoreFloat3(&particle.renderPos,
		              XMVectorLerp(XMLoadFloat3(&particle.prevPos), XMLoadFloat3(&particle.pos), alpha));
	}

	// root -> tip: each bone is rebuilt on its parent's new global, then turned about its head
	XMMATRIX parentGlobal = XMLoadFloat4x4(&animator->GetGlobalMatrix(chain.anchorNode));
	for (size_t i = 0; i < boneCount; i++)
	{
		const int node = chain.boneNodes[i];
		XMMATRIX global = XMLoadFloat4x4(&animator->GetLocalMatrix(node)) * parentGlobal;
		const XMVECTOR head = global.r[3];

		// where the bone's end is now: the next bone's head, or the virtual tail for the leaf
		const XMVECTOR endLocal = (i + 1 < boneCount)
			                          ? XMLoadFloat4x4(&animator->GetLocalMatrix(chain.boneNodes[i + 1])).r[3]
			                          : XMVectorSet(0.f, chain.tailLocalLength, 0.f, 1.f);
		const XMVECTOR currDir = XMVector3Transform(endLocal, global) - head;
		const XMVECTOR targetDir = XMVector3Transform(XMLoadFloat3(&chain.particles[i + 1].renderPos), worldToSkeleton) - head;

		if (XMVectorGetX(XMVector3LengthSq(currDir)) > minLength && XMVectorGetX(XMVector3LengthSq(targetDir)) > minLength)
		{
			const XMMATRIX rotation = RotationBetween(XMVector3Normalize(currDir), XMVector3Normalize(targetDir));
			global = global * XMMatrixTranslationFromVector(-head) * rotation * XMMatrixTranslationFromVector(head);
		}

		XMFLOAT4X4 stored;
		XMStoreFloat4x4(&stored, global);
		animator->SetGlobalMatrix(node, stored);
		parentGlobal = global;
	}
}
