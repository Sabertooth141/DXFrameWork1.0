#include "DragonAttackSelector.h"

#include <complex>
#include <valarray>

#include "DebugRenderer.h"
#include "DragonAttackData.h"

DragonAttackSelector::DragonAttackSelector(const std::vector<AttackOption>& inAttackOptions) :
	attackOptions(inAttackOptions),
	cooldownLeft(inAttackOptions.size(), 0.f),
	rejects(inAttackOptions.size(), AttackReject::TARGET),
	followUpIndices(inAttackOptions.size())
{
	for (int i = 0; i < GetAttkCount(); i++)
	{
		for (const std::string& followUpName : attackOptions[i].followUps)
		{
			for (int j = 0; j < GetAttkCount(); j++)
			{
				if (attackOptions[j].name == followUpName)
				{
					followUpIndices[i].push_back(j);
					break;
				}
			}
		}
	}
}

void DragonAttackSelector::TickCooldowns(float deltaTime)
{
	for (float& cdLeft : cooldownLeft)
	{
		cdLeft = (std::max)(cdLeft - deltaTime, 0.f);
	}
}

void DragonAttackSelector::Evaluate(const Perception& perception, int phase, const SelectorSpace& space, float deltaTime)
{
	UpdateTooClose(perception, phase, deltaTime);

	if (perception.hasTarget)
	{
		backOffEndPointXZ = GetEndPointXZ(space, -1.f, backOffCheckDist);
		backOffEndDist = GetEndPointDistFromCenter(space, -1.f, backOffCheckDist);
	}
	else
	{
		backOffEndDist = 0.f;
	}
	isCornered = isTooClose && backOffEndDist > GetSpaceLimit(space);

	bestAttkIndex = -1;

	for (int i = 0; i < GetAttkCount(); i++)
	{
		if (!attackOptions[i].isOpener)
		{
			rejects[i] = AttackReject::FOLLOW_UP_ONLY;
		}
		else
		{
			rejects[i] = Check(i, perception, phase, space);
		}

		if (rejects[i] != AttackReject::NONE)
		{
			continue;
		}

		if (bestAttkIndex < 0 || attackOptions[i].priority > attackOptions[bestAttkIndex].priority)
		{
			bestAttkIndex = i;
		}
	}

	// a back-off that only waits for the too close hold: Idle / Approach must not turn away from it
	isBackOffPending = false;
	if (tooCloseSec > 0.f && !isTooClose)
	{
		for (int i = 0; i < GetAttkCount(); i++)
		{
			if (attackOptions[i].isBackOff && rejects[i] == AttackReject::NOT_TOO_CLOSE)
			{
				isBackOffPending = true;
				break;
			}
		}
	}
}

void DragonAttackSelector::StartCooldown(int index)
{
	cooldownLeft[index] = attackOptions[index].cooldownSec;
}

int DragonAttackSelector::PickFollowUp(int fromIndex, const Perception& perception, int phase, const SelectorSpace& space)
{
	followUpCandidates.clear();
	followUpPickIndex = -1;

	if (fromIndex < 0 || fromIndex >= GetAttkCount())
	{
		return -1;
	}

	for (const int index : followUpIndices[fromIndex])
	{
		const AttackReject reject = Check(index, perception, phase, space);
		followUpCandidates.push_back({index, reject});
		if (reject != AttackReject::NONE)
		{
			continue;
		}

		if (followUpPickIndex < 0 || attackOptions[index].priority > attackOptions[followUpPickIndex].priority)
		{
			followUpPickIndex = index;
		}
	}

	return followUpPickIndex;
}

#ifndef NDEBUG
void DragonAttackSelector::DrawDebug(DebugRenderer& debugRenderer, const Perception& perception, const SelectorSpace& space) const
{
	const float y = space.selfPos.y + 0.05f;

	const DirectX::XMFLOAT4 gray{0.6f, 0.6f, 0.6f, 1.f};
	const DirectX::XMFLOAT4 orange{1.f, 0.6f, 0.2f, 1.f};
	const DirectX::XMFLOAT4 magenta{1.f, 0.2f, 0.8f, 1.f};
	const DirectX::XMFLOAT4 green{0.2f, 1.f, 0.3f, 1.f};
	const DirectX::XMFLOAT4 red{1.f, 0.25f, 0.2f, 1.f};
	const DirectX::XMFLOAT4 cyan{0.3f, 0.9f, 1.f, 1.f};

	// where a motion endpoint may land (arena - body radius - margin), not the visible arena edge
	debugRenderer.DrawCircleXZ({space.arenaCenterXZ.x, y, space.arenaCenterXZ.y}, GetSpaceLimit(space), cyan, 96);

	if (tooCloseRange > 0.f)
	{
		const DirectX::XMFLOAT4 ringColor = isTooClose ? magenta : tooCloseSec > 0.f ? orange : gray;
		debugRenderer.DrawCircleXZ({ space.selfPos.x, y, space.selfPos.z }, tooCloseRange, ringColor);
	}

	// back-off endpoint: body footprint after the slide | green = room | red = no room (cornered when also too close)
	if (perception.hasTarget)
	{
		const DirectX::XMFLOAT3 from{space.selfPos.x, y, space.selfPos.z};
		const DirectX::XMFLOAT3 endPoint{backOffEndPointXZ.x, y, backOffEndPointXZ.y};
		const DirectX::XMFLOAT4 endColor = backOffEndDist > GetSpaceLimit(space) ? red : green;

		debugRenderer.DrawLine3D(from, endPoint, endColor);
		debugRenderer.DrawCircleXZ(endPoint, space.bodyRadius, endColor);
	}
}
#endif

AttackReject DragonAttackSelector::Check(int index, const Perception& perception, int phase, const SelectorSpace& space) const
{
	const AttackOption& option = attackOptions[index];

	if (!perception.hasTarget)
	{
		return AttackReject::TARGET;
	}

	if ((option.phases & ToPhaseBit(phase)) == 0)
	{
		return AttackReject::PHASE;
	}

	if (cooldownLeft[index] > 0)
	{
		return AttackReject::COOLDOWN;
	}

	if (perception.distance < option.minRange || perception.distance > option.maxRange)
	{
		return AttackReject::RANGE;
	}

	if ((option.sectors & ToSectorBit(perception.sector)) == 0)
	{
		return AttackReject::SECTOR;
	}

	if (option.isBackOff && !isTooClose)
	{
		return AttackReject::NOT_TOO_CLOSE;
	}

	if (option.isBackOff && backOffEndDist > GetSpaceLimit(space))
	{
		return AttackReject::SPACE;
	}

	const AttackMotion& motion = option.attackMotion;
	if (motion.IsActive() && motion.checkDist > 0.f
		&& GetEndPointDistFromCenter(space, motion.forward, motion.checkDist) > GetSpaceLimit(space))
	{
		return AttackReject::SPACE;
	}

	return AttackReject::NONE;
}

void DragonAttackSelector::UpdateTooClose(const Perception& perception, int phase, float deltaTime)
{
	smallestMinRange = -1.f;

	if (perception.hasTarget)
	{
		for (int i = 0; i < GetAttkCount(); i++)
		{
			const AttackOption& option = attackOptions[i];
			const bool isUsableNow = option.isOpener && !option.isBackOff
				&& (option.phases & ToPhaseBit(phase)) != 0
				&& cooldownLeft[i] <= 0.f
				&& (option.sectors & ToSectorBit(perception.sector)) != 0;

			if (isUsableNow && (smallestMinRange < 0.f || option.minRange < smallestMinRange))
			{
				smallestMinRange = option.minRange;
			}
		}
	}

	// no usable move in this sector at all: nothing to do here but leave, so use a flat range
	tooCloseRange = smallestMinRange >= 0.f ? smallestMinRange : emptySectorTooCloseRange;
	const bool isRawTooClose = perception.hasTarget && tooCloseRange > 0.f && perception.distance < tooCloseRange;

	if (isRawTooClose)
	{
		tooCloseSec = tooCloseSec + deltaTime;
	}
	else
	{
		tooCloseSec = 0.f;
	}

	isTooClose = tooCloseSec >= tooCloseHoldSec;
}

DirectX::XMFLOAT2 DragonAttackSelector::GetEndPointXZ(const SelectorSpace& space, float forward, float dist) const
{
	const float dirX = std::sin(space.selfYaw);
	const float dirZ = std::cos(space.selfYaw);
	return {space.selfPos.x + dirX * forward * dist, space.selfPos.z + dirZ * forward * dist};
}

float DragonAttackSelector::GetEndPointDistFromCenter(const SelectorSpace& space, float forward, float dist) const
{
	const DirectX::XMFLOAT2 endPoint = GetEndPointXZ(space, forward, dist);
	const float deltaX = endPoint.x - space.arenaCenterXZ.x;
	const float deltaZ = endPoint.y - space.arenaCenterXZ.y;
	return std::sqrt(deltaX * deltaX + deltaZ * deltaZ);
}
