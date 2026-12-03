#include "ParticleSystem.h"

#include "VfxRenderer.h"

namespace
{
	// creates 2 unit vectors 90 to dir and each other
	void MakeBasis(DirectX::FXMVECTOR dir, DirectX::XMVECTOR& outU, DirectX::XMVECTOR& outV)
	{
		DirectX::XMVECTOR helper;
		if (fabsf(DirectX::XMVectorGetY(dir)) < 0.99f)
		{
			helper = DirectX::XMVectorSet(0.f, 1.f, 0.f, 0.f);
		}
		else
		{
			helper = DirectX::XMVectorSet(1.f, 0.f, 0.f, 0.f);
		}

		outU = DirectX::XMVector3Normalize(DirectX::XMVector3Cross(helper, dir));
		outV = DirectX::XMVector3Cross(dir, outU);
	}

	DirectX::XMVECTOR NormalizeOrFallback(DirectX::FXMVECTOR vector, DirectX::FXMVECTOR fallback)
	{
		using namespace DirectX;
		const float length = DirectX::XMVectorGetX(DirectX::XMVector3Length(vector));
		if (length > 1e-5f)
		{
			return vector / length;
		}

		return fallback;
	}
}

void ParticleSystem::SpawnBurst(const BurstDesc& burstDesc, const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& biasDir)
{
	using namespace DirectX;
	assert(burstDesc.minLifeSec > 0.f && burstDesc.maxLifeSec > 0.f && "BurstDesc streak lifetimes must be positive");

	const XMVECTOR normalDir = NormalizeOrFallback(XMLoadFloat3(&normal), XMVectorSet(0.f, 1.f, 0.f, 0.f));
	const XMVECTOR axis = NormalizeOrFallback(normalDir + XMLoadFloat3(&biasDir) * burstDesc.biasWeight, normalDir);
	XMVECTOR uDir, vDir;
	MakeBasis(axis, uDir, vDir);

	XMFLOAT3 spawnPoint;
	XMStoreFloat3(&spawnPoint, XMLoadFloat3(&origin) + normalDir * burstDesc.pushOut);

	// even spread over cone
	const float cosHalfAngle = cosf(XMConvertToRadians(burstDesc.coneHalfAngleDeg));
	const int count = std::clamp(burstDesc.count, 0, maxParticles - 1);

	for (int i = 0; i < count; i++)
	{
		const float cosTheata = RandomRange(cosHalfAngle, 1.f);
		const float sinTheata = sqrtf((std::max)(0.f, 1.f - cosTheata * cosTheata));
		const float phi = XM_2PI * Random0To1();
		const XMVECTOR dir = axis * cosTheata + (uDir * cosf(phi) + vDir * sinf(phi)) * sinTheata;

		Particle streak;
		streak.pos = spawnPoint;
		XMStoreFloat3(&streak.vel, dir * RandomRange(burstDesc.minSpeed, burstDesc.maxSpeed));
		streak.color = burstDesc.color;
		streak.lifeSec = RandomRange(burstDesc.minLifeSec, burstDesc.maxLifeSec);
		streak.size = burstDesc.streakWidth;
		streak.streakLengthSec = burstDesc.streakLengthSec;
		streak.gravity = burstDesc.gravity;
		streak.shape = ParticleShape::STREAK;
		Spawn(streak);
	}

	// flash spawned last
	if (burstDesc.flashLifeSec > 0.f)
	{
		Particle flash;
		flash.pos = spawnPoint;
		flash.color = burstDesc.flashColor;
		flash.lifeSec = burstDesc.flashLifeSec;
		flash.size = burstDesc.flashRadius;
		flash.shape = ParticleShape::DISC;
		Spawn(flash);
	}
}

void ParticleSystem::Update(float deltaTime)
{
	liveCount = 0;

	for (Particle& particle : particles)
	{
		if (!particle.IsAlive())
		{
			continue;
		}

		particle.ageSec += deltaTime;

		if (!particle.IsAlive())
		{
			continue;
		}

		particle.vel.y -= particle.gravity * deltaTime;
		particle.pos.x += particle.vel.x * deltaTime;
		particle.pos.y += particle.vel.y * deltaTime;
		particle.pos.z += particle.vel.z * deltaTime;

		liveCount++;
	}
}

void ParticleSystem::Draw(VfxRenderer& vfxRenderer) const
{
	for (const Particle& particle : particles)
	{
		if (!particle.IsAlive())
		{
			continue;
		}

		// brightness drop off at end
		const float t = particle.ageSec / particle.lifeSec;
		DirectX::XMFLOAT4 color = particle.color;
		color.w *= 1.f - t * t;

		if (particle.shape == ParticleShape::DISC)
		{
			vfxRenderer.DrawBillboardDisc(particle.pos, particle.size, color);
			continue;
		}

		// head = where it is now, tail = where it was streakLengthSec ago
		const DirectX::XMFLOAT3 tail{
			particle.pos.x - particle.vel.x * particle.streakLengthSec,
			particle.pos.y - particle.vel.y * particle.streakLengthSec,
			particle.pos.z - particle.vel.z * particle.streakLengthSec
		};
		vfxRenderer.DrawStreak(tail, particle.pos, particle.size, color);
	}
}

void ParticleSystem::Clear()
{
	for (Particle& particle : particles)
	{
		particle.ageSec = particle.lifeSec;
	}

	liveCount = 0;
}

void ParticleSystem::Spawn(const Particle& particle)
{
	Particle& slot = particles[nextIndex];
	if (slot.IsAlive())
	{
		overwriteCount += 1;
	}
	else
	{
		liveCount += 1;
	}

	slot = particle;
	nextIndex = (nextIndex + 1) % maxParticles;
}

float ParticleSystem::Random0To1()
{
	std::uniform_real_distribution<float> dist(0.f, 1.f);
	return dist(rng);
}

float ParticleSystem::RandomRange(float minVal, float maxval)
{
	return minVal + (maxval - minVal) * Random0To1();
}
