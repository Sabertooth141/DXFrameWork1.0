#pragma once
#include <array>
#include <cstdint>
#include <DirectXMath.h>
#include <random>

class VfxRenderer;

enum class ParticleShape : uint8_t
{
	STREAK,
	DISC
};

// one burst: count streaks in a cone + one flash disc. Defaults = hit sparks
struct BurstDesc
{
	// streaks
	int count = 14;
	float minSpeed = 6.f;
	float maxSpeed = 12.f;
	float minLifeSec = 0.18f;
	float maxLifeSec = 0.35f;
	float coneHalfAngleDeg = 55.f;
	float biasWeight = 1.f;
	float gravity = 12.f;
	float streakWidth = 0.03f;
	float streakLengthSec = 0.035f;
	DirectX::XMFLOAT4 color{1.f, 0.85f, 0.4f, 1.f};

	// spawn pooint pushing out from contact
	float pushOut = 0.05f;

	// flash on impact
	float flashRadius = 0.18f;
	float flashLifeSec = 0.06f;
	DirectX::XMFLOAT4 flashColor{1.f, 1.f, 1.f, 1.f};
};

struct Particle
{
	DirectX::XMFLOAT3 pos{};
	DirectX::XMFLOAT3 vel{};
	DirectX::XMFLOAT4 color{};
	float ageSec = 0.f;
	float lifeSec = 0.4f;
	float size = 0.f; // width / radius
	float streakLengthSec = 0.f;
	float gravity = 0.f;
	ParticleShape shape = ParticleShape::STREAK;

	bool IsAlive() const
	{
		return ageSec < lifeSec;
	}
};

class ParticleSystem
{
public:
	void SpawnBurst(const BurstDesc& burstDesc, const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& normal,
	                const DirectX::XMFLOAT3& biasDir);

	void Update(float deltaTime);
	void Draw(VfxRenderer& vfxRenderer) const;
	void Clear();

	int GetLiveCount() const
	{
		return liveCount;
	}

	int GetOverwriteCount() const
	{
		return overwriteCount;
	}

public:
	static constexpr int maxParticles = 2048;

private:
	void Spawn(const Particle& particle);
	float Random0To1();
	float RandomRange(float minVal, float maxval);

private:
	std::vector<Particle> particles = std::vector<Particle>(maxParticles);
	int nextIndex = 0;
	int liveCount = 0;
	int overwriteCount = 0;

	std::mt19937 rng{ std::random_device{}() };
};
