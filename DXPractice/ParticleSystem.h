#pragma once
#include <array>
#include <cstdint>
#include <DirectXMath.h>
#include <random>

#include "VfxAtlas.h"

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
	float flashSizeEndScale = 1.6f;
};

// one layer of an emitted effect (flame core / body / embers). Copied into each particle at spawn.
// Field order matters: VfxDebugComponent's "Copy as C++" writes them in this order (designated initializers)
struct ParticleLayerDesc
{
	ParticleShape shape = ParticleShape::DISC;
	float ratePerSec = 60.f;

	// speed = emitter speed x random scale, plus random sideways speed across the direction
	float speedScaleMin = 0.9f;
	float speedScaleMax = 1.1f;
	float sideJitter = 1.f; // m/s
	float spawnRadius = 0.f; // m, random offset across the direction

	float lifeMinSec = 0.5f;
	float lifeMaxSec = 0.8f;

	float sizeStart = 0.3f; // streak width / quad half size
	float sizeEnd = 1.f;
	float streakLengthSec = 0.f; // streaks only

	float drag = 2.f; // 1/s
	float gravity = 0.f; // m/s^2 down, negative = rises
	float rotationSpeedMaxDeg = 0.f; // random -max..max, quads only

	DirectX::XMFLOAT4 colorStart{1.f, 1.f, 1.f, 1.f};
	DirectX::XMFLOAT4 colorMid{1.f, 1.f, 1.f, 1.f};
	DirectX::XMFLOAT4 colorEnd{1.f, 1.f, 1.f, 0.f};
	float colorMidT = 0.5f;

	float erosion = 0.f;
	float floorFadeHeight = 0.f;
	float floorSpread = 0.f;
	bool isFloorColliding = false;

	// quads and streaks: each particle picks one random cell of `atlas` in [min, max] at spawn and keeps it.
	// vfxNoAtlasCell = procedural soft shape (round blob / tapered needle)
	VfxAtlasId atlas = VfxAtlasId::FLAME;
	int atlasCellMin = vfxNoAtlasCell;
	int atlasCellMax = vfxNoAtlasCell;

	// in flight: a slowly rising swirl field pushes the particle around (curl noise: it swirls, never bunches up).
	// strength 0 = off. scale = size of one swirl: small = jittery flutter, large = slow wide curves
	float turbulenceStrength = 0.f; // m/s^2, roughly the push inside a strong swirl
	float turbulenceScale = 1.f; // m

	// children (embers off the fire): while younger than childUntilAge01, every particle of this layer spawns
	// childRatePerSec particles of the child layer the emitter passes in (none passed = no children)
	float childRatePerSec = 0.f; // per particle
	float childInheritVelocity = 0.9f; // x the parent's velocity at that moment
	float childUntilAge01 = 0.6f; // only while the parent is young and bright
	float childSpawnScale = 0.6f; // spawn inside the parent's current size x this

	// streaks only. 0 = length from speed (speed x streakLengthSec, head at the particle: sparks, embers).
	// > 0 = fixed metres along the spawn direction, centred on the particle: stays put, snaps out, thins (hit slash)
	float streakLengthM = 0.f;
	float streakGrowSec = 0.f; // fixed length: time to extend from the centre to full length (ease-out), 0 = instant

	// second child layer (dust / soot off the fire): works like the children above, from a second layer the emitter
	// passes in. Own age window: soot comes off a puff that is old and burning out, embers off a young bright one
	float child2RatePerSec = 0.f; // per particle
	float child2InheritVelocity = 0.3f; // x the parent's velocity at that moment
	float child2FromAge01 = 0.35f; // starts once the parent is this old ...
	float child2UntilAge01 = 1.f; // ... and stops here
	float child2SpawnScale = 0.5f; // spawn inside the parent's current size x this
};

struct ParticleChildEmitter
{
	const ParticleLayerDesc* layer = nullptr;
	float ratePerSec = 0.f;
	float inheritVelocity = 0.f;
	float fromAge0To1 = 0.f;
	float untilAge0To1 = 0.f;
	float spawnScale = 1.f;
	float carry = 0.f;
};

struct Particle
{
	DirectX::XMFLOAT3 pos{};
	DirectX::XMFLOAT3 vel{};

	// colour over life: start -> mid (at colorMidT) -> end. Additive: black = gone
	DirectX::XMFLOAT4 colorStart{};
	DirectX::XMFLOAT4 colorMid{};
	DirectX::XMFLOAT4 colorEnd{};
	float colorMidT = 0.5f;

	float ageSec = 0.f;
	float lifeSec = 0.4f;

	// streak width / quad half size, ease-out from start to end
	float sizeStart = 0.f;
	float sizeEnd = 0.f;
	float streakLengthSec = 0.f;
	float streakLengthM = 0.f; // > 0 = fixed-length streak (see ParticleLayerDesc)
	float streakGrowSec = 0.f;
	DirectX::XMFLOAT3 streakAxis{}; // fixed length: unit direction, kept when it stops. Zero = its velocity's at spawn

	float gravity = 0.f;
	float drag = 0.f;

	float rotation = 0.f; // rad, quads only
	float rotationSpeed = 0.f; // rad/s

	float seed = 0.f; // 0..1: noise pattern, fallback slide direction
	float erosion = 0.f; // 0 = none, 1 = fully eaten by the end of life
	float floorFadeHeight = 0.f; // m, 0 = off

	float floorSpread = 0.f;
	bool isFloorColliding = false;
	bool isOnFloor = false;

	ParticleShape shape = ParticleShape::STREAK;
	VfxAtlasId atlas = VfxAtlasId::FLAME;
	int atlasCell = vfxNoAtlasCell;

	float turbulenceStrength = 0.f;
	float turbulenceScale = 1.f;

	// children: layer from the emitter (a FlamePresets entry: never resized, outlives every particle)
	std::array<ParticleChildEmitter, 2> children{};

	bool HasChildren() const
	{
		return children[0].layer || children[1].layer;
	}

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
	void Draw(VfxRenderer& vfxRenderer);
	void Clear();

	// one particle. preAgeSec: it was born that long ago -> aged and moved on by that much (spawn along a path)
	void Emit(const Particle& particle, float preAgeSec = 0.f);

	// rate-based spawning along the emitter's movement this frame (fromPos = last frame, toPos = now):
	// no gaps when the emitter moves fast. spawnCarry = the caller's leftover part of a particle, one per layer.
	// returns how many were spawned
	int EmitLayerAlongPath(const ParticleLayerDesc& layer, float& spawnCarry, const DirectX::XMFLOAT3& fromPos,
	                       const DirectX::XMFLOAT3& toPos, const DirectX::XMFLOAT3& dir, float baseSpeed,
	                       float deltaTime,
	                       const ParticleLayerDesc* childLayer = nullptr, const ParticleLayerDesc* child2Layer = nullptr);
	// burst of count layer particles in a cone around axis (hit slashes / dust): evenly over the cone's cap,
	// speed = baseSpeed x the layer's speed scale. leadSec moves each one forward along its own velocity without ageing it:
	// streakLengthSec / 2 = a streak straddles origin. ratePerSec unused
	void EmitLayerCone(const ParticleLayerDesc& layer, const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& axis,
	                   int count, float baseSpeed, float coneHalfAngleDeg, float leadSec = 0.f);
	// burst outward around a vertical axis (ground shockwave dust): count particles spread evenly around the circle.
	// layer.spawnRadius = how far from center they start, ratePerSec unused
	void EmitRing(const ParticleLayerDesc& layer, const DirectX::XMFLOAT3& center, int count, float baseSpeed,
	              float upTiltDeg);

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
	static constexpr int maxChildrenPerFrame = 256;

private:
	void Spawn(const Particle& particle);
	float Random0To1();
	float RandomRange(float minVal, float maxval);
	DirectX::XMVECTOR RandomInUnitSphere();
	// every layer value except position / velocity (random ranges rolled here)
	Particle MakeLayerParticle(const ParticleLayerDesc& layer,
	                           const ParticleLayerDesc* childLayer = nullptr, const ParticleLayerDesc* child2Layer = nullptr);
	void EmitChildren(Particle& parent, float deltaTime);

private:
	struct DepthIndex
	{
		float depth;
		int index;
	};

	std::vector<Particle> particles = std::vector<Particle>(maxParticles);
	int nextIndex = 0;
	int liveCount = 0;
	int overwriteCount = 0;

	std::vector<Particle> pendingChildren;
	std::vector<DepthIndex> drawOrder;
	float elapsedSec = 0.f;

	std::mt19937 rng{std::random_device{}()};
};
