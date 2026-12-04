#include "HitDetectionSystem.h"

#include "GameObject.h"

namespace
{
	constexpr int sweepSubSteps = 4;
	// hitboxes below this count as not moving
	constexpr float minSwingMove = 0.001f;

	Capsule3D LerpCapsule(const Capsule3D& startCapsule, const Capsule3D& endCapsule, float t)
	{
		using namespace DirectX;

		Capsule3D resultCapsule;
		XMStoreFloat3(&resultCapsule.centerA,
		              XMVectorLerp(XMLoadFloat3(&startCapsule.centerA), XMLoadFloat3(&endCapsule.centerA), t));
		XMStoreFloat3(&resultCapsule.centerB,
		              XMVectorLerp(XMLoadFloat3(&startCapsule.centerB), XMLoadFloat3(&endCapsule.centerB), t));
		resultCapsule.radius = endCapsule.radius;

		return resultCapsule;
	}

	CapsuleContact3D TestHitbox(const HitShape& hitbox, const Capsule3D& hurtbox)
	{
		if (!hitbox.desc.isSweeping || !hitbox.hasPrev)
		{
			return TestCapsuleVsCapsule(hitbox.world, hurtbox);
		}

		for (int step = 1; step <= sweepSubSteps; step++)
		{
			const float t = static_cast<float>(step) / sweepSubSteps;
			const CapsuleContact3D contact =
				TestCapsuleVsCapsule(LerpCapsule(hitbox.prevWorld, hitbox.world, t), hurtbox);
			if (contact.isOverlap)
			{
				return contact;
			}
		}

		return {};
	}

	DirectX::XMFLOAT3 ComputeSwingDir(const HitShape& hitbox, const DirectX::XMFLOAT3& contactPoint)
	{
		using namespace DirectX;

		XMFLOAT3 result{};
		if (!hitbox.hasPrev)
		{
			return result;
		}

		const XMVECTOR nowA = XMLoadFloat3(&hitbox.world.centerA);
		const XMVECTOR nowB = XMLoadFloat3(&hitbox.world.centerB);
		const XMVECTOR axis = nowB - nowA;
		const float axisLenSq = XMVectorGetX(XMVector3LengthSq(axis));

		float t = 0.f;
		if (axisLenSq > 1e-8f)
		{
			t = XMVectorGetX(XMVector3Dot(XMLoadFloat3(&contactPoint) - nowA, axis)) / axisLenSq;
			t = std::clamp(t, 0.f, 1.f);
		}

		const XMVECTOR nowPoint = XMVectorLerp(nowA, nowB, t);
		const XMVECTOR prevPoint = XMVectorLerp(XMLoadFloat3(&hitbox.prevWorld.centerA),
		                                        XMLoadFloat3(&hitbox.prevWorld.centerB), t);
		const XMVECTOR move = nowPoint - prevPoint;
		const float moveLength = XMVectorGetX(XMVector3Length(move));

		if (moveLength > minSwingMove)
		{
			XMStoreFloat3(&result, move / moveLength);
		}

		return result;
	}
}

void HitDetectionSystem::Update(float deltaTime)
{
	timeSec += deltaTime;

	for (HitVolumeComponent* volume : volumes)
	{
		volume->ApplyAnimationEvents();
		volume->UpdateWorldShapes();
	}

	std::vector<HitEvent> hitEvents;
	for (HitVolumeComponent* attacker : volumes)
	{
		for (HitVolumeComponent* victim : volumes)
		{
			if (attacker->owner != victim->owner)
			{
				DetectPair(*attacker, *victim, hitEvents);
			}
		}
	}

	for (const HitEvent& event : hitEvents)
	{
		event.attacker->NotifyHitDealt(event);
		event.victim->NotifyHitTaken(event);
	}
}

void HitDetectionSystem::UpdateShapesOnly()
{
	for (HitVolumeComponent* volume : volumes)
	{
		volume->UpdateWorldShapes();
	}
}

void HitDetectionSystem::DetectPair(HitVolumeComponent& attacker, HitVolumeComponent& victim, std::vector<HitEvent>& outHits) const
{
	const std::vector<HitGroup>& groups = attacker.GetGroups();
	const std::vector<HitShape>& attackerShapes = attacker.GetShapes();
	const std::vector<RuntimeHitShape>& runtimeShapes = attacker.GetRuntimeShapes();
	const std::vector<HitShape>& victimShapes = victim.GetShapes();

	for (int groupIndex = 0; groupIndex < static_cast<int>(groups.size()); groupIndex++)
	{
		if (!groups[groupIndex].isActive || !attacker.CanHit(groupIndex, victim.owner, timeSec))
		{
			continue;
		}

		// one hit per group per victim
		const HitShape* bestHurtbox = nullptr;
		DirectX::XMFLOAT3 bestSwingDir{};
		CapsuleContact3D bestContact;

		for (const HitShape& hitbox : attackerShapes)
		{
			if (hitbox.groupIndex != groupIndex || !hitbox.hasWorld)
			{
				continue;
			}

			for (const HitShape& hurtbox : victimShapes)
			{
				if (hurtbox.desc.role != HitVolumeRole::HURTBOX || !hurtbox.isEnabled)
				{
					continue;
				}

				const CapsuleContact3D contact = TestHitbox(hitbox, hurtbox.world);
				if (contact.isOverlap && (!bestHurtbox || contact.depth > bestContact.depth))
				{
					bestHurtbox = &hurtbox;
					bestContact = contact;
					bestSwingDir = ComputeSwingDir(hitbox, contact.contactPoint);
				}
			}
		}

		// runtime hitboxes (world space, tapered): swing dir = their own movement
		for (const RuntimeHitShape& runtimeShape : runtimeShapes)
		{
			if (runtimeShape.groupIndex != groupIndex)
			{
				continue;
			}

			for (const HitShape& hurtbox : victimShapes)
			{
				if (hurtbox.desc.role != HitVolumeRole::HURTBOX || !hurtbox.isEnabled)
				{
					continue;
				}

				const CapsuleContact3D contact = TestTaperedCapsuleVsCapsule(runtimeShape.world, hurtbox.world);
				if (contact.isOverlap && (!bestHurtbox || contact.depth > bestContact.depth))
				{
					bestHurtbox = &hurtbox;
					bestContact = contact;
					bestSwingDir = runtimeShape.moveDir;
				}
			}
		}

		if (!bestHurtbox)
		{
			continue;
		}

		attacker.RecordHit(groupIndex, victim.owner, timeSec);
		outHits.push_back({
			attacker.owner, victim.owner, groups[groupIndex].name, bestHurtbox->desc.name,
			bestContact.contactPoint, groups[groupIndex].activationCount,
			bestContact.normal, bestSwingDir
		});
	}
}
