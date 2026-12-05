#include "DragonAttackSelector.h"

#include <valarray>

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
		cdLeft = (std::max(cdLeft - deltaTime, 0.f));
	}
}

void DragonAttackSelector::Evaluate(const Perception& perception, int phase, const SelectorSpace& space, float deltaTime)
{
	UpdateTooClose(perception, phase, deltaTime);

	if (perception.hasTarget)
	{
		backOffEndDist = GetEndPointDistFromCenter(perception, space, -1.f, backOffCheckDist);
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

	if ((option.sectors & ToSectorBit(perception.sector)) == 0)
	{
		return AttackReject::SECTOR;
	}

	if (option.isBackOff && !isTooClose)
	{
		return AttackReject::NOT_TOO_CLOSE;
	}

	const AttackMotion& motion = option.attackMotion;
	if (motion.IsActive() && motion.checkDist > 0.f
		&& GetEndPointDistFromCenter(perception, space, motion.forward, motion.checkDist) > GetSpaceLimit(space))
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

	const bool isRawTooClose = smallestMinRange > 0.f && perception.distance < smallestMinRange;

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

float DragonAttackSelector::GetEndPointDistFromCenter(const Perception& perception, const SelectorSpace& space, float forward, float dist) const
{
	float dirX = perception.targetPos.x - space.selfPos.x;
	float dirZ = perception.targetPos.z - space.selfPos.z;
	const float length = std::sqrt(dirX * dirX + dirZ * dirZ);

	if (length > 1e-4f)
	{
		dirX /= length;
		dirZ /= length;
	}
	else
	{
		dirX = std::sin(space.selfYaw);
		dirZ = std::cos(space.selfYaw);
	}

	const float endX = space.selfPos.x + dirX * forward * dist - space.arenaCenterXZ.x;
	const float endZ = space.selfPos.z + dirZ * forward * dist - space.arenaCenterXZ.y;
	return std::sqrt(endX * endX + endZ * endZ);
}
