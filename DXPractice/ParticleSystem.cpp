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

	// ease-out over life: grows fast while it is fast, then settles (Draw and the children's spawn size)
	float SizeAt(const Particle& particle, float t)
	{
		const float sizeT = 1.f - (1.f - t) * (1.f - t);
		return particle.sizeStart + (particle.sizeEnd - particle.sizeStart) * sizeT;
	}

	// integer lattice point -> 0..1 (same mixing as the shaders' Hash2, third axis + salt = independent fields)
	float Hash3(int x, int y, int z, uint32_t salt)
	{
		uint32_t h = static_cast<uint32_t>(x) * 747796405u + static_cast<uint32_t>(y) * 2891336453u +
			static_cast<uint32_t>(z) * 2246822519u + salt * 1442695041u;
		h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
		h = (h >> 22u) ^ h;
		return static_cast<float>(h) / 4294967295.f;
	}

	// 3D value noise: random value on every lattice corner, smoothstep-blended inside the cell.
	// smoothstep (not linear): the slope is continuous too, so the swirl force never jumps at cell borders
	float ValueNoise3(float x, float y, float z, uint32_t salt)
	{
		const float floorX = floorf(x);
		const float floorY = floorf(y);
		const float floorZ = floorf(z);
		const int ix = static_cast<int>(floorX);
		const int iy = static_cast<int>(floorY);
		const int iz = static_cast<int>(floorZ);

		const float fx = x - floorX;
		const float fy = y - floorY;
		const float fz = z - floorZ;
		const float wx = fx * fx * (3.f - 2.f * fx);
		const float wy = fy * fy * (3.f - 2.f * fy);
		const float wz = fz * fz * (3.f - 2.f * fz);

		auto lerp = [](float a, float b, float t) { return a + (b - a) * t; };

		const float x00 = lerp(Hash3(ix, iy, iz, salt), Hash3(ix + 1, iy, iz, salt), wx);
		const float x10 = lerp(Hash3(ix, iy + 1, iz, salt), Hash3(ix + 1, iy + 1, iz, salt), wx);
		const float x01 = lerp(Hash3(ix, iy, iz + 1, salt), Hash3(ix + 1, iy, iz + 1, salt), wx);
		const float x11 = lerp(Hash3(ix, iy + 1, iz + 1, salt), Hash3(ix + 1, iy + 1, iz + 1, salt), wx);
		return lerp(lerp(x00, x10, wy), lerp(x01, x11, wy), wz);
	}

	// curl of three independent noise fields (psi = "vector potential"): a flow made only of swirls, with no
	// sources / sinks, so particles circle around each other instead of piling up or spreading from a point.
	// curl = (dPsiZ/dy - dPsiY/dz, dPsiX/dz - dPsiZ/dx, dPsiY/dx - dPsiX/dy), slopes by central differences
	DirectX::XMFLOAT3 CurlNoise(float x, float y, float z)
	{
		constexpr float eps = 0.05f; // in noise cells: small against one cell, large against float noise
		constexpr float inv2Eps = 1.f / (2.f * eps);
		constexpr uint32_t saltX = 11u;
		constexpr uint32_t saltY = 23u;
		constexpr uint32_t saltZ = 37u;

		const float dPsiZdY = (ValueNoise3(x, y + eps, z, saltZ) - ValueNoise3(x, y - eps, z, saltZ)) * inv2Eps;
		const float dPsiYdZ = (ValueNoise3(x, y, z + eps, saltY) - ValueNoise3(x, y, z - eps, saltY)) * inv2Eps;
		const float dPsiXdZ = (ValueNoise3(x, y, z + eps, saltX) - ValueNoise3(x, y, z - eps, saltX)) * inv2Eps;
		const float dPsiZdX = (ValueNoise3(x + eps, y, z, saltZ) - ValueNoise3(x - eps, y, z, saltZ)) * inv2Eps;
		const float dPsiYdX = (ValueNoise3(x + eps, y, z, saltY) - ValueNoise3(x - eps, y, z, saltY)) * inv2Eps;
		const float dPsiXdY = (ValueNoise3(x, y + eps, z, saltX) - ValueNoise3(x, y - eps, z, saltX)) * inv2Eps;

		return {dPsiZdY - dPsiYdZ, dPsiXdZ - dPsiZdX, dPsiYdX - dPsiXdY};
	}

	// swirl push for one frame. The field slides up through the world over time: swirls rise like hot air and
	// keep changing, so two embers passing the same spot a second apart take different paths
	void ApplyTurbulence(Particle& particle, float timeSec, float deltaTime)
	{
		constexpr float riseCellsPerSec = 0.35f;
		constexpr float minScale = 0.05f;

		const float invScale = 1.f / (std::max)(particle.turbulenceScale, minScale);
		const DirectX::XMFLOAT3 curl = CurlNoise(particle.pos.x * invScale,
		                                         particle.pos.y * invScale - timeSec * riseCellsPerSec,
		                                         particle.pos.z * invScale);

		const float push = particle.turbulenceStrength * deltaTime;
		particle.vel.x += curl.x * push;
		particle.vel.y += curl.y * push;
		particle.vel.z += curl.z * push;
	}

	// one particle into the VFX batch: soft / atlas quad, or a streak (from speed: tail streakLengthSec behind,
// fixed: centred on the particle along its spawn direction)
	void DrawParticle(VfxRenderer& vfxRenderer, const Particle& particle)
	{
		using namespace DirectX;

		// brightness drop off at end
		const float t = particle.ageSec / particle.lifeSec;
		XMFLOAT4 color = EvaluateColor(particle, t);
		color.w *= 1.f - t * t;

		const float size = SizeAt(particle, t);
		const XMFLOAT4 params{ particle.seed, t, particle.erosion, particle.floorFadeHeight };

		if (particle.shape == ParticleShape::DISC)
		{
			vfxRenderer.DrawBillboard(particle.pos, size, color, particle.rotation, params, particle.atlasCell, particle.atlas);
			return;
		}

		// fixed slash: snaps out from the centre (ease-out over streakGrowSec), then only thins (size) and fades (colour)
		if (particle.streakLengthM > 0.f)
		{
			float extend = 1.f;
			if (particle.streakGrowSec > 0.f)
			{
				const float grow = (std::min)(1.f, particle.ageSec / particle.streakGrowSec);
				extend = 1.f - (1.f - grow) * (1.f - grow);
			}

			const XMVECTOR center = XMLoadFloat3(&particle.pos);
			const XMVECTOR halfSpan = XMLoadFloat3(&particle.streakAxis) * (0.5f * particle.streakLengthM * extend);
			XMFLOAT3 tail, head;
			XMStoreFloat3(&tail, center - halfSpan);
			XMStoreFloat3(&head, center + halfSpan);
			vfxRenderer.DrawStreak(tail, head, size, color, params, particle.atlasCell, particle.atlas);
			return;
		}

		// head = where it is now, tail = where it was streakLengthSec ago
		const XMFLOAT3 tail{
			particle.pos.x - particle.vel.x * particle.streakLengthSec,
			particle.pos.y - particle.vel.y * particle.streakLengthSec,
			particle.pos.z - particle.vel.z * particle.streakLengthSec
		};

		// flying textured streak: never wider than its cell's shape allows (slash cells are 4:1), else a slowed-down one
		// squeezes the long cell into an upright quad
		float width = size;
		if (particle.atlasCell != vfxNoAtlasCell)
		{
			const float speed = sqrtf(particle.vel.x * particle.vel.x + particle.vel.y * particle.vel.y +
				particle.vel.z * particle.vel.z);
			width = (std::min)(width, speed * particle.streakLengthSec / VfxAtlasCellAspect(particle.atlas));
		}

		vfxRenderer.DrawStreak(tail, particle.pos, width, color, params, particle.atlasCell, particle.atlas);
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
	if (burstDesc.flashLifeSec > 0.f && burstDesc.flashRadius > 0.f)
	{
		Particle flash;
		flash.pos = spawnPoint;
		flash.colorStart = burstDesc.flashColor;
		flash.colorMid = burstDesc.flashColor;
		flash.colorEnd = burstDesc.flashColor;
		flash.lifeSec = burstDesc.flashLifeSec;
		flash.sizeStart = burstDesc.flashRadius;
		flash.sizeEnd = burstDesc.flashRadius * burstDesc.flashSizeEndScale;
		flash.seed = Random0To1();
		flash.shape = ParticleShape::DISC;
		Spawn(flash);
	}
}

void ParticleSystem::Update(float deltaTime)
{
	liveCount = 0;
	elapsedSec += deltaTime;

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

		if (particle.turbulenceStrength > 0.f)
		{
			ApplyTurbulence(particle, elapsedSec, deltaTime);
		}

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

		if (particle.HasChildren())
		{
			EmitChildren(particle, deltaTime);
		}

		liveCount++;
	}

	for (const Particle& child : pendingChildren)
	{
		Spawn(child);
	}
	pendingChildren.clear();
}

void ParticleSystem::Draw(VfxRenderer& vfxRenderer)
{
	using namespace DirectX;

	const XMVECTOR camPos = XMLoadFloat3(&vfxRenderer.GetCamPos());
	const XMVECTOR camForward = XMLoadFloat3(&vfxRenderer.GetCamForward());

	drawOrder.clear();
	for (int i = 0; i < maxParticles; i++)
	{
		const Particle& particle = particles[i];
		if (!particle.IsAlive())
		{
			continue;
		}

		const float depth = XMVectorGetX(XMVector3Dot(XMLoadFloat3(&particle.pos) - camPos, camForward));
		drawOrder.push_back({depth, i});
	}

	// deeper particles get drawn first
	std::ranges::sort(drawOrder, [](const DepthIndex& a, const DepthIndex& b)
	{
		if (a.depth != b.depth)
		{
			return a.depth > b.depth;
		}
		return a.index < b.index;
	});

	for (const DepthIndex& entry : drawOrder)
	{
		DrawParticle(vfxRenderer, particles[entry.index]);
	}
}

void ParticleSystem::Clear()
{
	for (Particle& particle : particles)
	{
		particle.ageSec = particle.lifeSec;
	}

	pendingChildren.clear();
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

DirectX::XMVECTOR ParticleSystem::RandomInUnitSphere()
{
	// rejection: even inside the ball (about 2 tries on average). Normalising a random cube point instead would
	// favour the cube's corner directions
	for (;;)
	{
		const float x = RandomRange(-1.f, 1.f);
		const float y = RandomRange(-1.f, 1.f);
		const float z = RandomRange(-1.f, 1.f);
		if (x * x + y * y + z * z <= 1.f)
		{
			return DirectX::XMVectorSet(x, y, z, 0.f);
		}
	}
}

void ParticleSystem::EmitChildren(Particle& parent, float deltaTime)
{
	using namespace DirectX;

	const float t = parent.ageSec / parent.lifeSec;
	const XMVECTOR parentPos = XMLoadFloat3(&parent.pos);
	const XMVECTOR parentVel = XMLoadFloat3(&parent.vel);
	const float parentSize = SizeAt(parent, t);

	for (ParticleChildEmitter& emitter : parent.children)
	{
		// outside its age window nothing builds up: no burst of saved-up children when the window opens
		if (!emitter.layer || emitter.ratePerSec <= 0.f || t < emitter.fromAge0To1 || t >= emitter.untilAge0To1)
		{
			continue;
		}

		emitter.carry += emitter.ratePerSec * deltaTime;
		const float spawnRadius = parentSize * emitter.spawnScale;
		const ParticleLayerDesc& childLayer = *emitter.layer;

		while (emitter.carry >= 1.f)
		{
			emitter.carry -= 1.f;

			// one cap for both slots
			if (static_cast<int>(pendingChildren.size()) >= maxChildrenPerFrame)
			{
				continue;
			}

			Particle child = MakeLayerParticle(childLayer);
			XMStoreFloat3(&child.pos, parentPos + RandomInUnitSphere() * spawnRadius);
			XMStoreFloat3(&child.vel, parentVel * emitter.inheritVelocity + RandomInUnitSphere() * childLayer.sideJitter);
			pendingChildren.push_back(child);
		}
	}
}

int ParticleSystem::EmitLayerAlongPath(const ParticleLayerDesc& layer, float& spawnCarry, const DirectX::XMFLOAT3& fromPos,
                                       const DirectX::XMFLOAT3& toPos, const DirectX::XMFLOAT3& dir, float baseSpeed,
                                       float deltaTime, const ParticleLayerDesc* childLayer, const ParticleLayerDesc* child2Layer)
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

		Particle particle = MakeLayerParticle(layer, childLayer, child2Layer);
		XMStoreFloat3(&particle.pos, XMVectorLerp(from, to, frameFraction) + offset);
		XMStoreFloat3(&particle.vel, axis * speed + jitter);
		Emit(particle, preAgeSec);
	}

	// keep only the leftover part (anything over the cap is dropped, not delayed)
	spawnCarry = phaseEnd - static_cast<float>(dueCount);
	return count;
}

void ParticleSystem::EmitLayerCone(const ParticleLayerDesc& layer, const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& axis,
	int count, float baseSpeed, float coneHalfAngleDeg, float leadSec)
{
	using namespace DirectX;

	constexpr int maxPerCall = 256; // a typo in a preset must not flush the whole pool

	const int clampedCount = std::clamp(count, 0, maxPerCall);
	const XMVECTOR axisDir = NormalizeOrFallback(XMLoadFloat3(&axis), XMVectorSet(0.f, 1.f, 0.f, 0.f));
	XMVECTOR uDir, vDir;
	MakeBasis(axisDir, uDir, vDir);

	const XMVECTOR originPos = XMLoadFloat3(&origin);
	const float cosHalfAngle = cosf(XMConvertToRadians(coneHalfAngleDeg));

	for (int i = 0; i < clampedCount; i++)
	{
		// even over the cone's cap: cos(theta) uniform (uniform theta would bunch them around the axis)
		const float cosTheta = RandomRange(cosHalfAngle, 1.f);
		const float sinTheta = sqrtf((std::max)(0.f, 1.f - cosTheta * cosTheta));
		const float phi = XM_2PI * Random0To1();
		const XMVECTOR dir = axisDir * cosTheta + (uDir * cosf(phi) + vDir * sinf(phi)) * sinTheta;

		// start spread: random point in a disc across the axis (sqrt of the random number only = even over the disc)
		const float offsetAngle = XM_2PI * Random0To1();
		const float offsetRadius = sqrtf(Random0To1()) * layer.spawnRadius;
		const XMVECTOR offset = (uDir * cosf(offsetAngle) + vDir * sinf(offsetAngle)) * offsetRadius;

		const float speed = baseSpeed * RandomRange(layer.speedScaleMin, layer.speedScaleMax);
		const XMVECTOR velocity = dir * speed + RandomInUnitSphere() * layer.sideJitter;

		Particle particle = MakeLayerParticle(layer);
		XMStoreFloat3(&particle.vel, velocity);
		XMStoreFloat3(&particle.pos, originPos + offset + velocity * leadSec);
		XMStoreFloat3(&particle.streakAxis, dir); // fixed-length streaks: exact direction even at speed 0
		Spawn(particle);
	}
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

Particle ParticleSystem::MakeLayerParticle(const ParticleLayerDesc& layer, const ParticleLayerDesc* childLayer, const ParticleLayerDesc* child2Layer)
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
	particle.streakLengthM = layer.streakLengthM;
	particle.streakGrowSec = layer.streakGrowSec;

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

	// one random cell for the whole life (no flicker); neighbours differ, the random rotation multiplies the variety.
	// clamped into that atlas: a hand-typed range can never read outside the sheet, and max below min just means "min"
	if (layer.atlasCellMin != vfxNoAtlasCell)
	{
		const int lastCell = VfxAtlasCellCount(layer.atlas) - 1;
		const int lowCell = std::clamp(layer.atlasCellMin, 0, lastCell);
		const int highCell = std::clamp(layer.atlasCellMax, lowCell, lastCell);
		std::uniform_int_distribution<int> cellDist(lowCell, highCell);
		particle.atlas = layer.atlas;
		particle.atlasCell = cellDist(rng);
	}

	particle.turbulenceStrength = layer.turbulenceStrength;
	particle.turbulenceScale = layer.turbulenceScale;

	// children need both: a rate on this layer and a child layer from the emitter
	if (childLayer && layer.childRatePerSec > 0.f)
	{
		particle.children[0] = {
			.layer = childLayer,
			.ratePerSec = layer.childRatePerSec,
			.inheritVelocity = layer.childInheritVelocity,
			.fromAge0To1 = 0.f,
			.untilAge0To1 = layer.childUntilAge01,
			.spawnScale = layer.childSpawnScale,
			.carry = Random0To1(),
		};
	}

	if (child2Layer && layer.child2RatePerSec > 0.f)
	{
		particle.children[1] = {
			.layer = child2Layer,
			.ratePerSec = layer.child2RatePerSec,
			.inheritVelocity = layer.child2InheritVelocity,
			.fromAge0To1 = layer.child2FromAge01,
			.untilAge0To1 = layer.child2UntilAge01,
			.spawnScale = layer.child2SpawnScale,
			.carry = Random0To1(),
		};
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

	// fixed-length streaks keep their spawn direction even after they stop. Emitters that know it set streakAxis
	// (EmitLayerCone); every other emitter's particles take their velocity's direction here
	if (slot.streakLengthM > 0.f)
	{
		using namespace DirectX;
		const XMVECTOR axis = XMLoadFloat3(&slot.streakAxis);
		if (XMVectorGetX(XMVector3LengthSq(axis)) < 1e-12f)
		{
			XMStoreFloat3(&slot.streakAxis, NormalizeOrFallback(XMLoadFloat3(&slot.vel), XMVectorSet(1.f, 0.f, 0.f, 0.f)));
		}
	}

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
