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

	DirectX::XMFLOAT4 LerpColor(const DirectX::XMFLOAT4& from, const DirectX::XMFLOAT4& to, float t)
	{
		DirectX::XMFLOAT4 result;
		DirectX::XMStoreFloat4(&result, DirectX::XMVectorLerp(DirectX::XMLoadFloat4(&from), DirectX::XMLoadFloat4(&to), t));
		return result;
	}

	// three keys: start -> mid over [0, midT], mid -> end over [midT, 1]
	DirectX::XMFLOAT4 EvaluateColor(const Particle& particle, float t)
	{
		const float midT = std::clamp(particle.colorMidT, 0.001f, 0.999f);
		if (t < midT)
		{
			return LerpColor(particle.colorStart, particle.colorMid, t / midT);
		}
		return LerpColor(particle.colorMid, particle.colorEnd, (t - midT) / (1.f - midT));
	}

	// y = 0 plane: stop there; the first touch turns the fall speed sideways so fire spreads along the ground.
	// only the first: gravity pushes a resting particle below 0 again every frame
	void CollideWithFloor(Particle& particle)
	{
		particle.pos.y = 0.f;
		const float fallSpeed = (std::max)(0.f, -particle.vel.y);
		particle.vel.y = 0.f;

		if (particle.isOnFloor)
		{
			return;
		}
		particle.isOnFloor = true;

		// spread along its own horizontal direction; straight down = direction from the seed
		float dirX = particle.vel.x;
		float dirZ = particle.vel.z;
		const float horizontalSpeed = sqrtf(dirX * dirX + dirZ * dirZ);
		if (horizontalSpeed > 1e-4f)
		{
			dirX /= horizontalSpeed;
			dirZ /= horizontalSpeed;
		}
		else
		{
			const float angle = DirectX::XM_2PI * particle.seed;
			dirX = cosf(angle);
			dirZ = sinf(angle);
		}

		particle.vel.x += dirX * fallSpeed * particle.floorSpread;
		particle.vel.z += dirZ * fallSpeed * particle.floorSpread;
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

		// constant colour / size: all keys equal
		Particle streak;
		streak.pos = spawnPoint;
		XMStoreFloat3(&streak.vel, dir * RandomRange(burstDesc.minSpeed, burstDesc.maxSpeed));
		streak.colorStart = burstDesc.color;
		streak.colorMid = burstDesc.color;
		streak.colorEnd = burstDesc.color;
		streak.lifeSec = RandomRange(burstDesc.minLifeSec, burstDesc.maxLifeSec);
		streak.sizeStart = burstDesc.streakWidth;
		streak.sizeEnd = burstDesc.streakWidth;
		streak.streakLengthSec = burstDesc.streakLengthSec;
		streak.gravity = burstDesc.gravity;
		streak.seed = Random0To1();
		streak.shape = ParticleShape::STREAK;
		Spawn(streak);
	}

	// flash spawned last
	if (burstDesc.flashLifeSec > 0.f)
	{
		Particle flash;
		flash.pos = spawnPoint;
		flash.colorStart = burstDesc.flashColor;
		flash.colorMid = burstDesc.flashColor;
		flash.colorEnd = burstDesc.flashColor;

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

		// add drag to particles
		const float dragFactor = expf(-particle.drag * deltaTime);
		particle.vel.x *= dragFactor;
		particle.vel.y *= dragFactor;
		particle.vel.z *= dragFactor;

		particle.pos.x += particle.vel.x * deltaTime;
		particle.pos.y += particle.vel.y * deltaTime;
		particle.pos.z += particle.vel.z * deltaTime;

		particle.rotation += particle.rotationSpeed * deltaTime;

		if (particle.isFloorColliding && particle.pos.y < 0.f)
		{
			CollideWithFloor(particle);
		}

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
		DirectX::XMFLOAT4 color = EvaluateColor(particle, t);
		color.w *= 1.f - t * t;

		// ease-out: grows fast while it is fast, then settles
		const float sizeT = 1.f - (1.f - t) * (1.f - t);
		const float size = particle.sizeStart + (particle.sizeEnd - particle.sizeStart) * sizeT;

		const DirectX::XMFLOAT4 params{particle.seed, t, particle.erosion, particle.floorFadeHeight};

		if (particle.shape == ParticleShape::DISC)
		{
			vfxRenderer.DrawBillboard(particle.pos, size, color, particle.rotation, params, particle.atlasCell);
			continue;
		}

		// head = where it is now, tail = where it was streakLengthSec ago
		const DirectX::XMFLOAT3 tail{
			particle.pos.x - particle.vel.x * particle.streakLengthSec,
			particle.pos.y - particle.vel.y * particle.streakLengthSec,
			particle.pos.z - particle.vel.z * particle.streakLengthSec
		};
		vfxRenderer.DrawStreak(tail, particle.pos, size, color, params);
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

void ParticleSystem::Emit(const Particle& particle, float preAgeSec)
{
	assert(particle.lifeSec > 0.f && "Particle lifetime must be positive");

	Particle born = particle;
	born.ageSec += preAgeSec;
	born.pos.x += born.vel.x * preAgeSec;
	born.pos.y += born.vel.y * preAgeSec;
	born.pos.z += born.vel.z * preAgeSec;
	Spawn(born);
}

int ParticleSystem::EmitLayerAlongPath(const ParticleLayerDesc& layer, float& spawnCarry, const DirectX::XMFLOAT3& fromPos,
                                       const DirectX::XMFLOAT3& toPos, const DirectX::XMFLOAT3& dir, float baseSpeed,
                                       float deltaTime)
{
	using namespace DirectX;

	constexpr int maxPerCall = 256; // a long hitch must not flush the whole pool in one frame

	if (layer.ratePerSec <= 0.f || deltaTime <= 0.f)
	{
		return 0;
	}

	// the phase grows by rate * dt over the frame; every whole number it passes is one particle
	const float framePhase = layer.ratePerSec * deltaTime;
	const float phaseEnd = spawnCarry + framePhase;
	const int dueCount = static_cast<int>(phaseEnd);
	const int count = (std::min)(dueCount, maxPerCall);

	const XMVECTOR from = XMLoadFloat3(&fromPos);
	const XMVECTOR to = XMLoadFloat3(&toPos);
	const XMVECTOR axis = NormalizeOrFallback(XMLoadFloat3(&dir), XMVectorSet(0.f, 0.f, 1.f, 0.f));
	XMVECTOR uDir, vDir;
	MakeBasis(axis, uDir, vDir);

	for (int i = 0; i < count; i++)
	{
		// when in this frame particle i was due: 0 = frame start (at fromPos), 1 = now (at toPos)
		const float frameFraction = (static_cast<float>(i + 1) - spawnCarry) / framePhase;
		const float preAgeSec = (1.f - frameFraction) * deltaTime;

		// two independent random points in a disc across the direction: sqrt spreads them evenly
		const float offsetAngle = XM_2PI * Random0To1();
		const float offsetRadius = sqrtf(Random0To1()) * layer.spawnRadius;
		const float jitterAngle = XM_2PI * Random0To1();
		const float jitterSpeed = sqrtf(Random0To1()) * layer.sideJitter;
		const XMVECTOR offset = (uDir * cosf(offsetAngle) + vDir * sinf(offsetAngle)) * offsetRadius;
		const XMVECTOR jitter = (uDir * cosf(jitterAngle) + vDir * sinf(jitterAngle)) * jitterSpeed;

		const float speed = baseSpeed * RandomRange(layer.speedScaleMin, layer.speedScaleMax);

		Particle particle = MakeLayerParticle(layer);
		XMStoreFloat3(&particle.pos, XMVectorLerp(from, to, frameFraction) + offset);
		XMStoreFloat3(&particle.vel, axis * speed + jitter);
		Emit(particle, preAgeSec);
	}

	// keep only the leftover part (anything over the cap is dropped, not delayed)
	spawnCarry = phaseEnd - static_cast<float>(dueCount);
	return count;
}

void ParticleSystem::EmitRing(const ParticleLayerDesc& layer, const DirectX::XMFLOAT3& center, int count, float baseSpeed,
                              float upTiltDeg)
{
	using namespace DirectX;

	const int clampedCount = std::clamp(count, 0, 256);
	const float tilt = XMConvertToRadians(upTiltDeg);
	const XMVECTOR centerPos = XMLoadFloat3(&center);
	const XMVECTOR up = XMVectorSet(0.f, 1.f, 0.f, 0.f);

	for (int i = 0; i < clampedCount; i++)
	{
		// one slice of the circle each, random inside it: even, but no visible pattern
		const float angle = XM_2PI * (static_cast<float>(i) + Random0To1()) / static_cast<float>(clampedCount);
		const XMVECTOR outward = XMVectorSet(cosf(angle), 0.f, sinf(angle), 0.f);
		const XMVECTOR dir = outward * cosf(tilt) + up * sinf(tilt);

		XMVECTOR uDir, vDir;
		MakeBasis(dir, uDir, vDir);
		const float jitterAngle = XM_2PI * Random0To1();
		const float jitterSpeed = sqrtf(Random0To1()) * layer.sideJitter;
		const XMVECTOR jitter = (uDir * cosf(jitterAngle) + vDir * sinf(jitterAngle)) * jitterSpeed;

		const float speed = baseSpeed * RandomRange(layer.speedScaleMin, layer.speedScaleMax);

		Particle particle = MakeLayerParticle(layer);
		XMStoreFloat3(&particle.pos, centerPos + outward * (layer.spawnRadius * RandomRange(0.8f, 1.f)));
		XMStoreFloat3(&particle.vel, dir * speed + jitter);
		Spawn(particle);
	}
}

Particle ParticleSystem::MakeLayerParticle(const ParticleLayerDesc& layer)
{
	constexpr float minLifeSec = 0.01f;

	Particle particle;
	particle.colorStart = layer.colorStart;
	particle.colorMid = layer.colorMid;
	particle.colorEnd = layer.colorEnd;
	particle.colorMidT = layer.colorMidT;

	particle.lifeSec = (std::max)(minLifeSec, RandomRange(layer.lifeMinSec, layer.lifeMaxSec));
	particle.sizeStart = layer.sizeStart;
	particle.sizeEnd = layer.sizeEnd;
	particle.streakLengthSec = layer.streakLengthSec;

	particle.gravity = layer.gravity;
	particle.drag = layer.drag;

	particle.rotation = DirectX::XM_2PI * Random0To1();
	particle.rotationSpeed = DirectX::XMConvertToRadians(layer.rotationSpeedMaxDeg) * RandomRange(-1.f, 1.f);

	particle.seed = Random0To1();
	particle.erosion = layer.erosion;
	particle.floorFadeHeight = layer.floorFadeHeight;
	particle.floorSpread = layer.floorSpread;
	particle.isFloorColliding = layer.isFloorColliding;
	particle.shape = layer.shape;

	// one random puff for the whole life (no flicker); neighbours differ, the random rotation multiplies the variety.
	// clamped: a hand-typed range can never read outside the sheet, and max below min just means "min"
	if (layer.atlasCellMin != vfxNoAtlasCell)
	{
		const int lowCell = std::clamp(layer.atlasCellMin, 0, vfxAtlasCellCount - 1);
		const int highCell = std::clamp(layer.atlasCellMax, lowCell, vfxAtlasCellCount - 1);
		std::uniform_int_distribution<int> cellDist(lowCell, highCell);
		particle.atlasCell = cellDist(rng);
	}
	return particle;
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
