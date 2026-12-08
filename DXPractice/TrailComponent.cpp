#include "TrailComponent.h"

#include "GameObject.h"
#include "HitVolumeComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"
#include "VfxRenderer.h"

namespace
{
	constexpr size_t maxSamples = 64; // slow motion stretches the history over many frames

	DirectX::XMFLOAT3 BonePoint(DirectX::FXMMATRIX boneWorld, const DirectX::XMFLOAT3& local)
	{
		using namespace DirectX;
		// same as hitboxes: scale dropped, offsets stay in metres
		XMVECTOR scale, rotation, position;
		XMMatrixDecompose(&scale, &rotation, &position, boneWorld);

		XMFLOAT3 result;
		XMStoreFloat3(&result, position + XMVector3Rotate(XMLoadFloat3(&local), rotation));
		return result;
	}
}

void TrailComponent::AddTrail(const TrailDesc& desc)
{
	trails.push_back({desc});
}

void TrailComponent::Start()
{
	MonoBehavior::Start();

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	hitVolume = owner->GetComponent<HitVolumeComponent>();
	if (!animator)
	{
		return;
	}

	for (Trail& trail : trails)
	{
		// if following shape skip
		if (!trail.desc.hitShape.empty())
		{
			continue;
		}

		trail.node = animator->FindNodeIndex(trail.desc.bone);
#ifndef NDEBUG
		if (trail.node < 0)
		{
			textRenderer->Log("[Trail] %s: bone '%s' missing, trail '%s' off", owner->GetName().c_str(),
			                  trail.desc.bone.c_str(), trail.desc.name.c_str());
		}
#endif
	}
}

void TrailComponent::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	if (!animator || !hitVolume)
	{
		return;
	}

	const float localDeltaTime = deltaTime * animator->GetTimeScale() * animator->GetHitstopScale();

	for (Trail& trail : trails)
	{
		if (trail.node >= 0 || !trail.desc.hitShape.empty())
		{
			Sample(trail, localDeltaTime);
		}
	}
}

void TrailComponent::DrawVFX(VfxRenderer& vfxRenderer) const
{
	for (const Trail& trail : trails)
	{
		DrawTrail(vfxRenderer, trail);
	}
}

void TrailComponent::Sample(Trail& trail, float localDeltaTime)
{
	const TrailDesc& desc = trail.desc;

	for (TrailSample& sample : trail.samples)
	{
		sample.ageSec += localDeltaTime;
	}
	std::erase_if(trail.samples, [&desc](const TrailSample& sample)
	{
		return sample.ageSec > desc.lengthSec;
	});

	const bool isGroupActive = hitVolume->IsGroupActive(desc.hitGroup);
	if (isGroupActive)
	{
		trail.tailTimer = desc.tailSec;
	}
	else
	{
		trail.tailTimer = (std::max)(0.f, trail.tailTimer - localDeltaTime);
	}

	const bool isOn = isGroupActive || trail.tailTimer > 0.f;

	if (isOn && !trail.wasOn)
	{
		for (TrailSample& sample : trail.samples)
		{
			if (sample.ageSec <= desc.leadSec)
			{
				sample.isLit = true;
			}
		}
	}
	trail.wasOn = isOn;

	if (localDeltaTime <= 0.f || trail.samples.size() >= maxSamples)
	{
		return;
	}

	DirectX::XMFLOAT3 base, tip;
	if (!ReadEndpoints(trail, base, tip))
	{
		return;
	}

	trail.samples.push_back({base, tip, 0.f, isOn});
}

bool TrailComponent::ReadEndpoints(Trail& trail, DirectX::XMFLOAT3& outBase, DirectX::XMFLOAT3& outTip)
{
	using namespace DirectX;

	const TrailDesc& desc = trail.desc;

	if (desc.hitShape.empty())
	{
		const XMMATRIX boneWorld = animator->GetNodeWorldMatrix(trail.node);
		outBase = BonePoint(boneWorld, desc.baseLocal);
		outTip = BonePoint(boneWorld, desc.tipLocal);
		return true;
	}

	const HitShape* shape = hitVolume->FindShape(desc.hitShape);
	if (!shape || shape->nodeIndex < 0)
	{
#ifndef NDEBUG
		if (!trail.hasLoggedMissingShape)
		{
			textRenderer->Log("[Trail] %s: hit shape '%s' missing or not on a bone, trail '%s' off",
				owner->GetName().c_str(), desc.hitShape.c_str(), desc.name.c_str());
		}
#endif
		trail.hasLoggedMissingShape = true;
		return false;
	}

	// along a -> b in bone space first, then to world: same result as lerping the world points
	const XMVECTOR localA = XMLoadFloat3(&shape->desc.localCenterA);
	const XMVECTOR localB = XMLoadFloat3(&shape->desc.localCenterB);
	XMFLOAT3 localBase, localTip;
	XMStoreFloat3(&localBase, XMVectorLerp(localA, localB, desc.baseU));
	XMStoreFloat3(&localTip, XMVectorLerp(localA, localB, desc.tipU));

	// this frame's pose: the hit volume's own world shapes update after LateUpdate
	const XMMATRIX boneWorld = animator->GetNodeWorldMatrix(shape->nodeIndex);
	outBase = BonePoint(boneWorld, localBase);
	outTip = BonePoint(boneWorld, localTip);
	return true;
}

void TrailComponent::DrawTrail(VfxRenderer& vfxRenderer, const Trail& trail) const
{
	using namespace DirectX;

	const std::vector<TrailSample>& samples = trail.samples;
	const TrailDesc& desc = trail.desc;
	const int count = static_cast<int>(samples.size());
	const int steps = (std::max)(1, desc.subdivisions);
	const XMFLOAT4 noParams{0.f, 0.f, 0.f, 0.f};

	for (int i = 0; i < count - 1; i++)
	{
		if (!samples[i].isLit || !samples[i + 1].isLit)
		{
			continue;
		}

		// neighbours for the curve; the ends reuse themselves
		const TrailSample& s0 = samples[(std::max)(i - 1, 0)];
		const TrailSample& s1 = samples[i];
		const TrailSample& s2 = samples[i + 1];
		const TrailSample& s3 = samples[(std::min)(i + 2, count - 1)];

		const XMVECTOR base0 = XMLoadFloat3(&s0.base), base1 = XMLoadFloat3(&s1.base);
		const XMVECTOR base2 = XMLoadFloat3(&s2.base), base3 = XMLoadFloat3(&s3.base);
		const XMVECTOR tip0 = XMLoadFloat3(&s0.tip), tip1 = XMLoadFloat3(&s1.tip);
		const XMVECTOR tip2 = XMLoadFloat3(&s2.tip), tip3 = XMLoadFloat3(&s3.tip);

		for (int step = 0; step < steps; step++)
		{
			const float t0 = static_cast<float>(step) / steps;
			const float t1 = static_cast<float>(step + 1) / steps;

			// fade by age: bright at the blade, gone at lengthSec
			auto colorAt = [&](float t)
			{
				const float age = s1.ageSec + (s2.ageSec - s1.ageSec) * t;
				const float life = (std::max)(0.f, 1.f - age / desc.lengthSec);
				XMFLOAT4 color = desc.color;
				color.w *= life * life;
				return color;
			};
			const XMFLOAT4 color0 = colorAt(t0);
			const XMFLOAT4 color1 = colorAt(t1);

			// base edge uv.x -1, tip edge +1: soft band across the blade
			VFXVertex baseA{{}, color0, {-1.f, 0.f}, noParams};
			VFXVertex tipA{{}, color0, {1.f, 0.f}, noParams};
			VFXVertex tipB{{}, color1, {1.f, 0.f}, noParams};
			VFXVertex baseB{{}, color1, {-1.f, 0.f}, noParams};
			XMStoreFloat3(&baseA.pos, XMVectorCatmullRom(base0, base1, base2, base3, t0));
			XMStoreFloat3(&tipA.pos, XMVectorCatmullRom(tip0, tip1, tip2, tip3, t0));
			XMStoreFloat3(&tipB.pos, XMVectorCatmullRom(tip0, tip1, tip2, tip3, t1));
			XMStoreFloat3(&baseB.pos, XMVectorCatmullRom(base0, base1, base2, base3, t1));
			vfxRenderer.AddVertexQuad(baseA, tipA, tipB, baseB);
		}
	}
}
