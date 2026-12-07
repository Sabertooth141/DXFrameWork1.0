#pragma once
#include <cstdint>
#include <DirectXMath.h>
#include <vector>

class DebugRenderer;
struct Perception;
struct AttackOption;

// first filter that failed for each attackoption || order of evaluation
enum class AttackReject : uint8_t
{
	NONE,
	FOLLOW_UP_ONLY, // if not an opener
	TARGET, // if no target
	PHASE, // if not in phase
	COOLDOWN, // if under cooldown
	RANGE, // if not in range 
	SECTOR, // in not in dir sector
	NOT_TOO_CLOSE, // back-off option while not too close
	SPACE // motion endpoint outside the arena
};

inline const char* ToString(AttackReject reject)
{
	switch (reject)
	{
	case AttackReject::NONE:
		return "valid";
	case AttackReject::FOLLOW_UP_ONLY:
		return "follow-up only";
	case AttackReject::TARGET:
		return "no target";
	case AttackReject::PHASE:
		return "phase";
	case AttackReject::COOLDOWN:
		return "cooldown";
	case AttackReject::RANGE:
		return "range";
	case AttackReject::SECTOR:
		return "sector";
	case AttackReject::NOT_TOO_CLOSE:
		return "not too close";
	case AttackReject::SPACE:
		return "space";
	}

	return "?";
}

struct FollowUpCandidate
{
	int index = -1;
	AttackReject reject = AttackReject::NONE;
};

struct SelectorSpace
{
	DirectX::XMFLOAT3 selfPos{};
	float selfYaw = 0.f;
	DirectX::XMFLOAT2 arenaCenterXZ{};
	float arenaRadius = 0.f;
	float bodyRadius = 0.f;
};

// evaluate once per frame per option
class DragonAttackSelector
{
public:
	explicit DragonAttackSelector(const std::vector<AttackOption>& inAttackOptions);

	void TickCooldowns(float deltaTime);
	void Evaluate(const Perception& perception, int phase, const SelectorSpace& space, float deltaTime);
	void StartCooldown(int index);

	int PickFollowUp(int fromIndex, const Perception& perception, int phase, const SelectorSpace& space);

#ifndef NDEBUG
	void DrawDebug(DebugRenderer& debugRenderer, const Perception& perception, const SelectorSpace& space) const;
#endif

	const std::vector<FollowUpCandidate>& GetFollowUpCandidates() const
	{
		return followUpCandidates;
	}

	int GetFollowUpPickIndex() const
	{
		return followUpPickIndex;
	}

	// nothing valid = -1
	int GetBestAttkIndex() const
	{
		return bestAttkIndex;
	}

	int GetAttkCount() const
	{
		return static_cast<int>(attackOptions.size());
	}

	const AttackOption& GetOption(int index) const
	{
		return attackOptions[index];
	}

	float GetCooldownLeft(int index) const
	{
		return cooldownLeft[index];
	}

	AttackReject GetReject(int index) const
	{
		return rejects[index];
	}

	bool IsTooClose() const
	{
		return isTooClose;
	}

	bool IsCornered() const
	{
		return isCornered;
	}

	float GetTooCloseSec() const
	{
		return tooCloseSec;
	}

	// < 0 = no opener counts this frame (never too close)
	float GetSmallestMinRange() const
	{
		return smallestMinRange;
	}

	float GetBackOffEndDist() const
	{
		return backOffEndDist;
	}

	// how far from the arena center an endpoint may land
	float GetSpaceLimit(const SelectorSpace& space) const
	{
		return space.arenaRadius - space.bodyRadius - spaceMargin;
	}

	bool IsBackOffPending() const
	{
		return isBackOffPending;
	}

	// distance the too close check used this frame (smallest minRange, or the empty sector fallback)
	float GetTooCloseRange() const
	{
		return tooCloseRange;
	}

	int GetLinkedFollowUp(int fromIndex) const
	{
		if (fromIndex < 0 || fromIndex >= GetAttkCount() || followUpIndices[fromIndex].empty())
		{
			return -1;
		}

		return followUpIndices[fromIndex].front();
	}

	// selfPos + facing * forward * dist, XZ: the back-off goes along her facing, not away from the player
	DirectX::XMFLOAT2 GetEndPointXZ(const SelectorSpace& space, float forward, float dist) const;

public:
	float tooCloseHoldSec = 0.5f;
	float backOffCheckDist = 14.f;
	float spaceMargin = 1.f;

	float emptySectorTooCloseRange = 5.f; // no usable move in this sector: too close inside this

private:
	AttackReject Check(int index, const Perception& perception, int phase, const SelectorSpace& space) const;
	void UpdateTooClose(const Perception& perception, int phase, float deltaTime);

	// XZ distance from the arena center of that endpoint
	float GetEndPointDistFromCenter(const SelectorSpace& space, float forward, float dist) const;

private:
	const std::vector<AttackOption>& attackOptions;
	std::vector<float> cooldownLeft; // cooldown left per option
	std::vector<AttackReject> rejects; // reject reason per option
	int bestAttkIndex = -1;

	// for combo
	std::vector<std::vector<int>> followUpIndices;
	std::vector<FollowUpCandidate> followUpCandidates;
	int followUpPickIndex = -1;

	// back off
	float tooCloseRange = 0.f;
	bool isBackOffPending = false;
	float smallestMinRange = -1.f;
	float tooCloseSec = 0.f;
	bool isTooClose = false;
	bool isCornered = false;
	float backOffEndDist = 0.f;
	DirectX::XMFLOAT2 backOffEndPointXZ{};
};
