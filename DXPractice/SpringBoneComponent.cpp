#include "SpringBoneComponent.h"

#include <cmath>

#include "DebugRenderer.h"
#include "GameContext.h"
#include "GameObject.h"
#include "SkeletalAnimatorComponent.h"
#include "Skeleton.h"
#include "SpringBoneFile.h"
#include "SpringBoneSystem.h"

namespace
{
	constexpr float gravityAccel = 9.8f; // m/s^2, world space is metres
	constexpr float minLength = 1e-6f;

	void DebugLog(const std::string& text)
	{
#ifndef NDEBUG
		OutputDebugStringA(("[SpringBone] " + text + "\n").c_str());
#else
		(void)text;
#endif
	}

	float BlendRange(const SpringRange& range, float t)
	{
		return range.root + (range.tip - range.root) * t;
	}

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

void SpringBoneComponent::LoadFile(const std::string& path)
{
	SpringBoneDesc loaded;
	const SpringBoneFile::Result result = SpringBoneFile::Load(path, loaded);

	for (const std::string& warning : result.warnings)
	{
		DebugLog(path + ": " + warning);
	}
	DebugLog(path + ": " + result.message);

	Build(result.ok ? loaded : SpringBoneDesc{});
}

void SpringBoneComponent::Build(const SpringBoneDesc springBoneDesc)
{
	chains.clear();
	groups = springBoneDesc.groupDescs;
	iterations = springBoneDesc.iterations;
	accumulatorSec = 0.f;
	hasStarted = false; // next Update starts from the animated pose

	std::vector<bool> isSimulated(animator->GetSkeleton().nodes.size(), false);
	for (const SpringChainDesc& chainDesc : springBoneDesc.chainDescs)
	{
		const auto group = std::find_if(groups.begin(), groups.end(), [&chainDesc](const SpringGroupDesc& candidate)
		{
			return candidate.name == chainDesc.groupName;
		});

		if (group == groups.end())
		{
			DebugLog("chain " + chainDesc.rootBone + ": unknown group \"" + chainDesc.groupName + "\", skipped");
			continue;
		}

		BuildChain(chainDesc, static_cast<int>(group - groups.begin()), isSimulated);
	}

	ApplyGroupParams();

	size_t boneCount = 0;
	for (const SpringChain& chain : chains)
	{
		boneCount += chain.boneNodes.size();
	}
	DebugLog("built " + std::to_string(chains.size()) + " chains, " + std::to_string(boneCount) + " bones");
}

void SpringBoneComponent::ApplyGroupParams()
{
	for (SpringChain& chain : chains)
	{
		const SpringGroupDesc& group = groups[chain.groupIndex];
		const size_t lastIndex = chain.particles.size() - 1;

		for (size_t i = 1; i <= lastIndex; i++)
		{
			const float t = static_cast<float>(i) / static_cast<float>(lastIndex);

			SpringParticle& particle = chain.particles[i];
			particle.stiffness = BlendRange(group.stiffness, t);
			particle.drag = BlendRange(group.drag, t);
			particle.gravityScale = BlendRange(group.gravity, t);
			particle.radius = BlendRange(group.radius, t);
			particle.inertia = BlendRange(group.inertia, t);
		}
	}
}

#ifndef NDEBUG
void SpringBoneComponent::DrawDebug(DebugRenderer& debugRenderer) const
{
	// edit mode: never ticked, nothing to show
	if (!hasStarted)
	{
		return;
	}

	const float pinnedRadius = 0.01f;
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

			const bool isPinned = (i == 0);
			debugRenderer.DrawSphere3D(particle.renderPos, isPinned ? pinnedRadius : particle.radius,
				isPinned ? pinnedColor : simColor);
		}
	}
}
#endif

void SpringBoneComponent::BuildChain(const SpringChainDesc& desc, int groupIndex, std::vector<bool>& isSimulated)
{
	const Skeleton& skeleton = animator->GetSkeleton();
	const int nodeCount = static_cast<int>(skeleton.nodes.size());
	const int rootNode = animator->FindNodeIndex(desc.rootBone);
	if (rootNode < 0 || skeleton.nodes[rootNode].parent < 0)
	{
		DebugLog("chain " + desc.rootBone + ": unknown or parentless root bone, skipped");
		return;
	}

	SpringChain chain;
	chain.anchorNode = skeleton.nodes[rootNode].parent;
	chain.groupIndex = groupIndex;
	chain.tailLength = desc.tailLen;

	// walk down to the leaf, children come after parents
	int node = rootNode;
	while (node >= 0)
	{
		if (isSimulated[node])
		{
			DebugLog("chain " + desc.rootBone + ": " + skeleton.nodes[node].name + " is already in another chain, skipped");
			return;
		}
		chain.boneNodes.push_back(node);

		int child = -1;
		int childCount = 0;
		for (int i = node + 1; i < nodeCount; i++)
		{
			if (skeleton.nodes[i].parent == node)
			{
				childCount++;
				if (child < 0)
				{
					child = i;
				}
			}
		}

		if (childCount > 1)
		{
			DebugLog("chain " + desc.rootBone + ": branches at " + skeleton.nodes[node].name + ", skipped");
			return;
		}

		node = child;
	}

	for (const int bone : chain.boneNodes)
	{
		isSimulated[bone] = true;
	}

	chain.particles.resize(chain.boneNodes.size() + 1);
	chain.restLen.resize(chain.boneNodes.size());
	chains.push_back(std::move(chain));
}

void SpringBoneComponent::ComputeRestPose(SpringChain& chain, DirectX::FXMMATRIX skeletonToWorld)
{
	using namespace DirectX;

	// anchor global x animated locals: never reads a global this component wrote
	const XMMATRIX anchorGlobal = XMLoadFloat4x4(&animator->GetGlobalMatrix(chain.anchorNode));
	XMMATRIX global = anchorGlobal;
	const size_t boneCount = chain.boneNodes.size();

	for (size_t i = 0; i < boneCount; i++)
	{
		global = XMLoadFloat4x4(&animator->GetLocalMatrix(chain.boneNodes[i])) * global;

		SpringParticle& particle = chain.particles[i];
		particle.prevRestPos = particle.restPos;
		XMStoreFloat3(&particle.restPos, XMVector3Transform(global.r[3], skeletonToWorld));
	}

	// virtual tail: the leaf extended along its own +y
	const XMVECTOR leafHead = XMLoadFloat3(&chain.particles[boneCount - 1].restPos);
	float tailLength = chain.tailLength;
	if (tailLength <= 0.f)
	{
		// default: as long as the leaf's own offset from its parent
		const XMVECTOR parentHead = (boneCount > 1)
			                            ? XMLoadFloat3(&chain.particles[boneCount - 2].restPos)
			                            : XMVector3Transform(anchorGlobal.r[3], skeletonToWorld);
		tailLength = XMVectorGetX(XMVector3Length(leafHead - parentHead));
	}

	const XMVECTOR leafAxis = XMVector3Normalize(
		XMVector3TransformNormal(XMVectorSet(0.f, 1.f, 0.f, 0.f), global * skeletonToWorld));

	SpringParticle& tail = chain.particles[boneCount];
	tail.prevRestPos = tail.restPos;
	XMStoreFloat3(&tail.restPos, leafHead + leafAxis * tailLength);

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
	const float gravityStep = -gravityAccel * fixedStepSec * fixedStepSec;

	XMStoreFloat3(&particles[0].pos, BlendedRest(particles[0], restBlend));
	particles[0].prevPos = particles[0].pos;

	for (size_t i = 1; i < particles.size(); i++)
	{
		SpringParticle& particle = particles[i];
		const XMVECTOR pos = XMLoadFloat3(&particle.pos);

		// verlet: last step's motion minus drag, plus gravity
		const XMVECTOR velocity = (pos - XMLoadFloat3(&particle.prevPos)) * (1.f - particle.drag);
		XMVECTOR newPos = pos + velocity + XMVectorSet(0.f, gravityStep * particle.gravityScale, 0.f, 0.f);

		// stiffness: toward the rest shape, measured from the parent particle
		const XMVECTOR restBone = BlendedRest(particle, restBlend) - BlendedRest(particles[i - 1], restBlend);
		const XMVECTOR target = XMLoadFloat3(&particles[i - 1].pos) + restBone;
		newPos += (target - newPos) * particle.stiffness;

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

		// where the bone points now: the next bone's head, or along its own +y for the leaf
		const XMVECTOR endLocal = (i + 1 < boneCount)
			                          ? XMLoadFloat4x4(&animator->GetLocalMatrix(chain.boneNodes[i + 1])).r[3]
			                          : XMVectorSet(0.f, 1.f, 0.f, 1.f);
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
