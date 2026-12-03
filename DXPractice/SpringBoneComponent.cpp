#include "SpringBoneComponent.h"

#include <cmath>
#include <complex>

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

	// closest point to p on segment a-b (a == b: a sphere's centre)
	DirectX::XMVECTOR ClosestOnSegment(DirectX::FXMVECTOR p, DirectX::FXMVECTOR a, DirectX::FXMVECTOR b)
	{
		using namespace DirectX;

		const XMVECTOR ab = b - a;
		const float lengthSq = XMVectorGetX(XMVector3LengthSq(ab));
		if (lengthSq < minLength)
		{
			return a;
		}

		const float t = XMVectorGetX(XMVector3Dot(p - a, ab)) / lengthSq;
		return a + ab * (std::max)(0.f, (std::min)(1.f, t));
	}

	// moves each particle by (1 - inertia) of the character's motion this frame. pos and prevPos move
	// together, so the carried share is not velocity: the cloth rides along instead of being yanked
	void CarryWithOwner(SpringChain& chain, DirectX::FXMMATRIX ownerMove)
	{
		using namespace DirectX;

		for (size_t i = 1; i < chain.particles.size(); i++)
		{
			SpringParticle& particle = chain.particles[i];
			const float carry = 1.f - particle.inertia;
			if (carry <= 0.f)
			{
				continue;
			}

			const XMVECTOR pos = XMLoadFloat3(&particle.pos);
			const XMVECTOR prevPos = XMLoadFloat3(&particle.prevPos);
			XMStoreFloat3(&particle.pos, pos + (XMVector3Transform(pos, ownerMove) - pos) * carry);
			XMStoreFloat3(&particle.prevPos, prevPos + (XMVector3Transform(prevPos, ownerMove) - prevPos) * carry);
		}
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
	using namespace DirectX;

	if (chains.empty())
	{
		return;
	}

	const float simDeltaSec = deltaTime * animator->GetTimeScale() * animator->GetHitstopScale();
	const XMMATRIX ownerWorld = owner->GetTransform()->GetMatrix();

	// a big jump in one frame (an editor drag while paused): start again instead of whipping across
	if (hasStarted)
	{
		const float jump = XMVectorGetX(XMVector3Length(ownerWorld.r[3] - XMLoadFloat4x4(&prevOwnerWorld).r[3]));
		if (jump > teleportDistance)
		{
			DebugLog("owner moved " + std::to_string(jump) + " m in one frame, reset");
			hasStarted = false;
		}
	}
	const bool isContinuing = hasStarted;

	const XMMATRIX skeletonToWorld = animator->GetSkeletonToWorld();
	for (SpringChain& chain : chains)
	{
		ComputeRestPose(chain, skeletonToWorld);
	}
	UpdateColliders();

	if (!hasStarted)
	{
		hasStarted = true;
		for (SpringChain& chain : chains)
		{
			ResetToRest(chain);

			// let it fall into its hanging shape before the first frame, then drop the leftover swing
			for (int step = 0; step < settleSteps; step++)
			{
				Step(chain, 1.f);
			}

			for (SpringParticle& particle : chain.particles)
			{
				particle.prevPos = particle.pos;
				particle.renderPos = particle.pos;
			}
		}
	}

	// inertia: carry the cloth along with the character's motion since last frame
	if (isContinuing)
	{
		const XMMATRIX ownerMove = XMMatrixInverse(nullptr, XMLoadFloat4x4(&prevOwnerWorld)) * ownerWorld;
		for (SpringChain& chain : chains)
		{
			CarryWithOwner(chain, ownerMove);
		}
	}
	XMStoreFloat4x4(&prevOwnerWorld, ownerWorld);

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
	const XMMATRIX worldToSkeleton = XMMatrixInverse(nullptr, skeletonToWorld);
	for (SpringChain& chain : chains)
	{
		WriteBack(chain, worldToSkeleton, alpha);
	}

	animator->RebuildPalette();
}

void SpringBoneComponent::LoadFile(const std::string& path)
{
	dataPath = path;

	std::string message;
	if (!ReloadFile(message))
	{
		// a missing or broken file turns the cloth off instead of guessing
		Build(SpringBoneDesc{});
	}

	loadMessage = message;
	DebugLog(path + ": " + message);
}

void SpringBoneComponent::Build(const SpringBoneDesc& springBoneDesc)
{
	desc = springBoneDesc; // kept whole, skipped entries included, so Save never drops a hand-typed line
	chains.clear();
	iterations = desc.iterations;
	accumulatorSec = 0.f;
	hasStarted = false; // next Update starts from the animated pose

	std::vector<bool> isSimulated(animator->GetSkeleton().nodes.size(), false);
	for (int i = 0; i < static_cast<int>(desc.chainDescs.size()); i++)
	{
		const SpringChainDesc& chainDesc = desc.chainDescs[i];
		const auto group = std::find_if(desc.groupDescs.begin(), desc.groupDescs.end(),
		                                [&chainDesc](const SpringGroupDesc& candidate)
		                                {
			                                return candidate.name == chainDesc.groupName;
		                                });

		if (group == desc.groupDescs.end())
		{
			DebugLog("chain " + chainDesc.rootBone + ": unknown group \"" + chainDesc.groupName + "\", skipped");
			continue;
		}

		BuildChain(chainDesc, i, static_cast<int>(group - desc.groupDescs.begin()), isSimulated);
	}

	BuildColliders();
	ApplyGroupParams();

	size_t boneCount = 0;
	for (const SpringChain& chain : chains)
	{
		boneCount += chain.boneNodes.size();
	}
	DebugLog("built " + std::to_string(chains.size()) + " chains, " + std::to_string(boneCount) + " bones, "
		+ std::to_string(colliders.size()) + " colliders");
}

void SpringBoneComponent::ApplyGroupParams()
{
	for (SpringChain& chain : chains)
	{
		const SpringGroupDesc& group = desc.groupDescs[chain.groupIndex];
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
			particle.maxAngleCos = std::cos(DirectX::XMConvertToRadians(BlendRange(group.maxAngle, t)));
		}
	}
}

void SpringBoneComponent::SetIterations(int inIterations)
{
	iterations = (std::max)(1, (std::min)(8, inIterations));
	desc.iterations = iterations;
}

void SpringBoneComponent::SetGroup(int groupIndex, const SpringGroupDesc& group)
{
	assert(groupIndex >= 0 && groupIndex < static_cast<int>(desc.groupDescs.size()));

	desc.groupDescs[groupIndex] = group;
	ApplyGroupParams();
}

void SpringBoneComponent::SetChainTail(int chainDescIndex, float tailLen)
{
	assert(chainDescIndex >= 0 && chainDescIndex < static_cast<int>(desc.chainDescs.size()));

	desc.chainDescs[chainDescIndex].tailLen = tailLen;
	for (SpringChain& chain : chains)
	{
		if (chain.descIndex == chainDescIndex)
		{
			chain.tailLength = tailLen;
		}
	}
}

void SpringBoneComponent::SetColliders(const std::vector<SpringColliderDesc>& colliderDescs)
{
	desc.colliderDescs = colliderDescs;
	BuildColliders(); // colliders only: the cloth keeps its state
}

bool SpringBoneComponent::IsChainLoaded(int chainDescIndex) const
{
	return std::any_of(chains.begin(), chains.end(), [chainDescIndex](const SpringChain& chain)
	{
		return chain.descIndex == chainDescIndex;
	});
}

bool SpringBoneComponent::IsColliderLoaded(int colliderDescIndex) const
{
	return std::any_of(colliders.begin(), colliders.end(), [colliderDescIndex](const SpringCollider& collider)
	{
		return collider.descIndex == colliderDescIndex;
	});
}

void SpringBoneComponent::ResetSim()
{
	hasStarted = false;
	accumulatorSec = 0.f;
}

bool SpringBoneComponent::ReloadFile(std::string& outMessage)
{
	SpringBoneDesc loaded;
	const SpringBoneFile::Result result = SpringBoneFile::Load(dataPath, loaded);
	for (const std::string& warning : result.warnings)
	{
		DebugLog(dataPath + ": " + warning);
	}

	outMessage = result.message;
	isFileBroken = result.fileFound && !result.ok;
	if (result.ok)
	{
		Build(loaded);
	}
	return result.ok;
}

bool SpringBoneComponent::SaveFile(std::string& outMessage) const
{
	if (dataPath.empty())
	{
		outMessage = "保存先なし（LoadFile で登録されていません）";
		return false;
	}

	if (isFileBroken)
	{
		outMessage = "保存しません：ファイルの読み込みに失敗しています（修正して「元に戻す」）";
		return false;
	}

	const SpringBoneFile::Result result = SpringBoneFile::Save(dataPath, desc);
	outMessage = result.message;
	return result.ok;
}

void SpringBoneComponent::BuildChain(const SpringChainDesc& chainDesc, int chainDescIndex, int groupIndex,
                                     std::vector<bool>& isSimulated)
{
	const Skeleton& skeleton = animator->GetSkeleton();
	const int nodeCount = static_cast<int>(skeleton.nodes.size());
	const int rootNode = animator->FindNodeIndex(chainDesc.rootBone);
	if (rootNode < 0 || skeleton.nodes[rootNode].parent < 0)
	{
		DebugLog("chain " + chainDesc.rootBone + ": unknown or parentless root bone, skipped");
		return;
	}

	SpringChain chain;
	chain.anchorNode = skeleton.nodes[rootNode].parent;
	chain.groupIndex = groupIndex;
	chain.descIndex = chainDescIndex;
	chain.tailLength = chainDesc.tailLen;

	// walk down to the leaf, children come after parents
	int node = rootNode;
	while (node >= 0)
	{
		if (isSimulated[node])
		{
			DebugLog("chain " + chainDesc.rootBone + ": " + skeleton.nodes[node].name + " is already in another chain, skipped");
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
			DebugLog("chain " + chainDesc.rootBone + ": branches at " + skeleton.nodes[node].name + ", skipped");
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

void SpringBoneComponent::BuildColliders()
{
	std::vector<bool> isSimulated(animator->GetSkeleton().nodes.size(), false);
	for (const SpringChain& chain : chains)
	{
		for (const int bone : chain.boneNodes)
		{
			isSimulated[bone] = true;
		}
	}

	colliders.clear();
	groupColliders.assign(desc.groupDescs.size(), {});

	for (int d = 0; d < static_cast<int>(desc.colliderDescs.size()); d++)
	{
		const SpringColliderDesc& colliderDesc = desc.colliderDescs[d];
		const int boneNode = animator->FindNodeIndex(colliderDesc.boneName);
		if (boneNode < 0)
		{
			DebugLog("collider " + colliderDesc.name + ": unknown bone \"" + colliderDesc.boneName + "\", skipped");
			continue;
		}

		if (isSimulated[boneNode])
		{
			DebugLog("collider " + colliderDesc.name + ": " + colliderDesc.boneName + " is a spring bone, skipped");
			continue;
		}

		for (const std::string& groupName : colliderDesc.groupNames)
		{
			const bool isKnown = std::any_of(desc.groupDescs.begin(), desc.groupDescs.end(),
			                                 [&groupName](const SpringGroupDesc& group)
			                                 {
				                                 return group.name == groupName;
			                                 });
			if (!isKnown)
			{
				DebugLog("collider " + colliderDesc.name + ": unknown group \"" + groupName + "\", ignored");
			}
		}

		const int colliderIndex = static_cast<int>(colliders.size());
		for (size_t g = 0; g < desc.groupDescs.size(); g++)
		{
			const bool isListed = colliderDesc.groupNames.empty()
				|| std::find(colliderDesc.groupNames.begin(), colliderDesc.groupNames.end(), desc.groupDescs[g].name)
				!= colliderDesc.groupNames.end();
			if (isListed)
			{
				groupColliders[g].push_back(colliderIndex);
			}
		}

		colliders.push_back({colliderDesc, boneNode, d});
	}
}

void SpringBoneComponent::ComputeColliderEnds(const SpringCollider& collider, DirectX::XMFLOAT3& outA,
                                              DirectX::XMFLOAT3& outB) const
{
	using namespace DirectX;

	// same as hit volumes: the bone's rotation only, offsets and radius in world metres
	XMVECTOR scale, rotation, position;
	XMMatrixDecompose(&scale, &rotation, &position, animator->GetNodeWorldMatrix(collider.boneNode));

	XMStoreFloat3(&outA, position + XMVector3Rotate(XMLoadFloat3(&collider.desc.localCenterA), rotation));
	XMStoreFloat3(&outB, position + XMVector3Rotate(XMLoadFloat3(&collider.desc.localCenterB), rotation));
}

void SpringBoneComponent::UpdateColliders()
{
	for (SpringCollider& collider : colliders)
	{
		ComputeColliderEnds(collider, collider.worldA, collider.worldB);
	}
}

#ifndef NDEBUG
void SpringBoneComponent::DrawDebug(DebugRenderer& debugRenderer, bool isShowingAll) const
{
	const float pinnedRadius = 0.01f;
	const DirectX::XMFLOAT4 simColor{1.f, 0.85f, 0.f, 1.f};
	const DirectX::XMFLOAT4 pinnedColor{0.f, 1.f, 1.f, 1.f};
	const DirectX::XMFLOAT4 restColor{0.5f, 0.5f, 0.5f, 1.f};
	const DirectX::XMFLOAT4 colliderColor{0.3f, 0.6f, 1.f, 1.f};
	const DirectX::XMFLOAT4 highlightColor{1.f, 1.f, 1.f, 1.f};

	// colliders work in edit mode too: ends come from the current bone, not the last tick
	if (isShowingAll || isDrawingColliders)
	{
		for (const SpringCollider& collider : colliders)
		{
			DirectX::XMFLOAT3 a, b;
			ComputeColliderEnds(collider, a, b);
			const bool isHighlighted = collider.descIndex == highlightedCollider;
			debugRenderer.DrawCapsule3D(a, b, collider.desc.radius, isHighlighted ? highlightColor : colliderColor);
		}
	}

	// edit mode: never ticked, no particles yet
	if (!hasStarted)
	{
		return;
	}

	const bool isDrawingSim = isShowingAll || isDrawingParticles;
	const bool isDrawingRestShape = isShowingAll || isDrawingRest;
	for (const SpringChain& chain : chains)
	{
		for (size_t i = 0; i < chain.particles.size(); i++)
		{
			const SpringParticle& particle = chain.particles[i];
			if (i > 0)
			{
				const SpringParticle& parent = chain.particles[i - 1];
				if (isDrawingRestShape)
				{
					debugRenderer.DrawLine3D(parent.restPos, particle.restPos, restColor);
				}
				if (isDrawingSim)
				{
					debugRenderer.DrawLine3D(parent.renderPos, particle.renderPos, simColor);
				}
			}

			if (isDrawingSim)
			{
				const bool isPinned = (i == 0);
				debugRenderer.DrawSphere3D(particle.renderPos, isPinned ? pinnedRadius : particle.radius,
				                           isPinned ? pinnedColor : simColor);
			}
		}
	}
}
#endif

void SpringBoneComponent::Collide(SpringChain& chain) const
{
	using namespace DirectX;

	for (const int colliderIndex : groupColliders[chain.groupIndex])
	{
		const SpringCollider& collider = colliders[colliderIndex];
		const XMVECTOR a = XMLoadFloat3(&collider.worldA);
		const XMVECTOR b = XMLoadFloat3(&collider.worldB);

		for (size_t i = 1; i < chain.particles.size(); i++)
		{
			SpringParticle& particle = chain.particles[i];
			const XMVECTOR pos = XMLoadFloat3(&particle.pos);
			const XMVECTOR closest = ClosestOnSegment(pos, a, b);
			const XMVECTOR away = pos - closest;
			const float distance = XMVectorGetX(XMVector3Length(away));
			const float minDistance = collider.desc.radius + particle.radius;

			// outside, or exactly on the axis (no direction to push in)
			if (distance >= minDistance || distance < minLength)
			{
				continue;
			}

			XMStoreFloat3(&particle.pos, closest + away * (minDistance / distance));
		}
	}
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
	const float maxStepMove = maxSpeed * fixedStepSec;

	XMStoreFloat3(&particles[0].pos, BlendedRest(particles[0], restBlend));
	particles[0].prevPos = particles[0].pos;

	for (size_t i = 1; i < particles.size(); i++)
	{
		SpringParticle& particle = particles[i];
		const XMVECTOR pos = XMLoadFloat3(&particle.pos);

		// verlet: last step's motion minus drag, capped so a frame spike can't explode it, plus gravity
		XMVECTOR velocity = (pos - XMLoadFloat3(&particle.prevPos)) * (1.f - particle.drag);
		const float stepMove = XMVectorGetX(XMVector3Length(velocity));
		if (stepMove > maxStepMove)
		{
			velocity *= maxStepMove / stepMove;
		}
		XMVECTOR newPos = pos + velocity + XMVectorSet(0.f, gravityStep * particle.gravityScale, 0.f, 0.f);

		// stiffness = bending: carry on the way the segment above points.
		// the root bone has no segment above, so it follows the body's rest direction (follicle / waistband)
		const XMVECTOR parentPos = XMLoadFloat3(&particles[i - 1].pos);
		const XMVECTOR aboveDir = (i == 1)
			? BlendedRest(particles[1], restBlend) - BlendedRest(particles[0], restBlend)
			: parentPos - XMLoadFloat3(&particles[i - 2].pos);
		const float aboveLength = XMVectorGetX(XMVector3Length(aboveDir));
		const float segmentLength = chain.restLen[i - 1];
		if (aboveLength > minLength && segmentLength > minLength)
		{
			const XMVECTOR target = parentPos + aboveDir * (segmentLength / aboveLength);

			// stiffness in g's: bent by one segment length, it pulls back as hard as gravity pulls down
			const float pull = (std::min)(1.f, particle.stiffness * gravityAccel * fixedStepSec * fixedStepSec / segmentLength);
			newPos += (target - newPos) * pull;
		}

		particle.prevPos = particle.pos;
		XMStoreFloat3(&particle.pos, newPos);
	}

	// length, then collisions: ends on the push so no step leaves cloth inside a leg,
	// the next pass (or step) undoes the small stretch the push causes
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

		ClampToRestCone(chain, restBlend);
		Collide(chain);
	}
}

void SpringBoneComponent::ClampToRestCone(SpringChain& chain, float restBlend) const
{
	using namespace DirectX;
	std::vector<SpringParticle>& particles = chain.particles;

	for (size_t i = 1; i < particles.size(); i++)
	{
		SpringParticle& particle = particles[i];
		if (particle.maxAngleCos <= -1.f)
		{
			continue;
		}

		const XMVECTOR parentPos = XMLoadFloat3(&particles[i - 1].pos);
		const XMVECTOR offset = XMLoadFloat3(&particle.pos) - parentPos;
		const float length = XMVectorGetX(XMVector3Length(offset));
		const XMVECTOR restOffset = BlendedRest(particle, restBlend) - BlendedRest(particles[i - 1], restBlend);
		if (length < minLength || XMVectorGetX(XMVector3LengthSq(restOffset)) < minLength)
		{
			continue;
		}

		const XMVECTOR dir = offset / length;
		const XMVECTOR restDir = XMVector3Normalize(restOffset);
		const float cosAngle = XMVectorGetX(XMVector3Dot(dir, restDir));
		if (cosAngle >= particle.maxAngleCos)
		{
			continue; // inside the cone
		}

		// the part of dir sideways to restDir: which way it bent. folded straight back has none, skip
		const XMVECTOR side = dir - restDir * cosAngle;
		if (XMVectorGetX(XMVector3LengthSq(side)) < minLength)
		{
			continue;
		}

		// same bend direction, but exactly at the cone's edge
		const float sinLimit = std::sqrt((std::max)(0.f, 1.f - particle.maxAngleCos * particle.maxAngleCos));
		const XMVECTOR clamped = restDir * particle.maxAngleCos + XMVector3Normalize(side) * sinLimit;
		XMStoreFloat3(&particle.pos, parentPos + clamped * length);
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
