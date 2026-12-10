#include "HitVfxPresets.h"

#include "Camera3D.h"
#include "VfxAtlas.h"

namespace
{
	// first looks, per level only length / width / life change. Copy as C++ writes complete layers over these calls.
	// core: textured slash cell (white-hot line + tapered ends), width = the whole cell (its line is ~2-12 % of it)
	ParticleLayerDesc SlashCoreLayer(float lengthM, float widthStart, float lifeSec)
	{
		return {
			.shape = ParticleShape::STREAK,
			.ratePerSec = 0.f,
			.speedScaleMin = 1.f, // core and glow drift together
			.speedScaleMax = 1.f,
			.sideJitter = 0.f,
			.spawnRadius = 0.f,
			.lifeMinSec = lifeSec, // same life as the glow: they fade together
			.lifeMaxSec = lifeSec,
			.sizeStart = widthStart,
			.sizeEnd = widthStart * 0.1f,
			.streakLengthSec = 0.f,
			.drag = 6.f,
			.gravity = 0.f,
			.rotationSpeedMaxDeg = 0.f,
			.colorStart = { 0.6f, 0.85f, 1.f, 1.f }, // edge colour: the dense line itself goes white in the shader
			.colorMid = { 0.45f, 0.75f, 1.f, 0.9f },
			.colorEnd = { 0.3f, 0.55f, 1.f, 0.f },
			.colorMidT = 0.3f,
			.erosion = 0.f,
			.floorFadeHeight = 0.f,
			.floorSpread = 0.f,
			.isFloorColliding = false,
			.atlas = VfxAtlasId::SLASH,
			.atlasCellMin = 0,
			.atlasCellMax = VfxAtlasCellCount(VfxAtlasId::SLASH) - 1,
			.streakLengthM = lengthM,
			.streakGrowSec = 0.03f,
		};
	}

	// glow: soft tapered needle (no atlas), wider and dimmer than the core, blue: the fake bloom halo
	ParticleLayerDesc SlashGlowLayer(float lengthM, float widthStart, float lifeSec)
	{
		return {
			.shape = ParticleShape::STREAK,
			.ratePerSec = 0.f,
			.speedScaleMin = 1.f,
			.speedScaleMax = 1.f,
			.sideJitter = 0.f,
			.spawnRadius = 0.f,
			.lifeMinSec = lifeSec,
			.lifeMaxSec = lifeSec,
			.sizeStart = widthStart,
			.sizeEnd = widthStart * 0.15f,
			.streakLengthSec = 0.f,
			.drag = 6.f,
			.gravity = 0.f,
			.rotationSpeedMaxDeg = 0.f,
			.colorStart = { 0.3f, 0.6f, 1.f, 1.f },
			.colorMid = { 0.2f, 0.5f, 1.f, 0.7f },
			.colorEnd = { 0.15f, 0.35f, 1.f, 0.f },
			.colorMidT = 0.3f,
			.erosion = 0.f,
			.floorFadeHeight = 0.f,
			.floorSpread = 0.f,
			.isFloorColliding = false,
			.streakLengthM = lengthM * 1.05f, // a little past the core's tips
			.streakGrowSec = 0.03f,
		};
	}

	// cells 0-10 = the round puffs of dust_puffs_4x4 (11-15 = wisps)
	ParticleLayerDesc DustLayer(float sizeStart, float sizeEnd, float lifeMaxSec)
	{
		return {
			.shape = ParticleShape::DISC,
			.ratePerSec = 0.f,
			.speedScaleMin = 0.6f,
			.speedScaleMax = 1.2f,
			.sideJitter = 0.4f,
			.spawnRadius = 0.12f,
			.lifeMinSec = lifeMaxSec * 0.6f,
			.lifeMaxSec = lifeMaxSec,
			.sizeStart = sizeStart,
			.sizeEnd = sizeEnd,
			.streakLengthSec = 0.f,
			.drag = 3.f,
			.gravity = 1.2f, // positive: settles (embers rise, dust falls)
			.rotationSpeedMaxDeg = 50.f,
			.colorStart = { 0.6f, 0.56f, 0.5f, 0.85f }, // lit dust: rgb = albedo, a = opacity
			.colorMid = { 0.55f, 0.51f, 0.46f, 0.6f },
			.colorEnd = { 0.5f, 0.47f, 0.43f, 0.f },
			.colorMidT = 0.35f,
			.erosion = 0.35f,
			.floorFadeHeight = 0.25f,
			.floorSpread = 0.3f,
			.isFloorColliding = true,
			.atlas = VfxAtlasId::DUST,
			.atlasCellMin = 0,
			.atlasCellMax = 10,
			.turbulenceStrength = 1.5f,
			.turbulenceScale = 0.8f,
		};
	}

	// slash life > the level's longest hitstop (0.15 s): still on screen through the freeze, fading after it
	std::array<HitVfxPreset, hitVfxLevelCount> BuildHitVfxPresets()
	{
		return { {
			{
				.name = "light",
				.slashCore = SlashCoreLayer(4.f, 0.6f, 0.18f),
				.slashGlow = SlashGlowLayer(4.f, 0.15f, 0.18f),
				.slashDriftSpeed = 1.f,
				.sparks = { .count = 9, .minSpeed = 5.f, .maxSpeed = 10.f, .flashRadius = 0.06f },
				.dust = DustLayer(0.14f, 0.4f, 0.9f),
				.dustCount = 3,
				.dustSpeed = 2.f,
				.dustConeDeg = 45.f,
				.dustSwingBias = 0.5f,
				.pushOut = 0.15f,
			},
			{
				.name = "medium",
				.slashCore = SlashCoreLayer(6.f, 0.8f, 0.22f),
				.slashGlow = SlashGlowLayer(6.f, 0.25f, 0.22f),
				.slashDriftSpeed = 1.5f,
				.sparks = { .count = 15, .minSpeed = 5.f, .maxSpeed = 10.f, .flashRadius = 0.06f },
				.dust = DustLayer(0.18f, 0.55f, 1.1f),
				.dustCount = 5,
				.dustSpeed = 2.5f,
				.dustConeDeg = 50.f,
				.dustSwingBias = 0.5f,
				.pushOut = 0.15f,
			},
			{
				.name = "heavy",
				.slashCore = SlashCoreLayer(8.f, 1.f, 0.28f),
				.slashGlow = SlashGlowLayer(8.f, 0.25f, 0.28f),
				.slashDriftSpeed = 2.f,
				.sparks = { .count = 22, .minSpeed = 7.f, .maxSpeed = 15.f, .maxLifeSec = 0.42f, .flashRadius = 0.06f, .flashLifeSec = 0.08f },
				.dust = DustLayer(0.22f, 0.75f, 1.3f),
				.dustCount = 8,
				.dustSpeed = 3.2f,
				.dustConeDeg = 60.f,
				.dustSwingBias = 0.5f,
				.pushOut = 0.18f,
			},
		} };
	}

	DirectX::XMVECTOR NormalizeOrFallback(DirectX::FXMVECTOR vector, DirectX::FXMVECTOR fallback)
	{
		const float lengthSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(vector));
		return lengthSq > 1e-8f ? DirectX::XMVector3Normalize(vector) : fallback;
	}
}

std::array<HitVfxPreset, hitVfxLevelCount>& HitVfxPresets()
{
	static std::array<HitVfxPreset, hitVfxLevelCount> presets = BuildHitVfxPresets();
	return presets;
}

const HitVfxPreset& GetHitVfxPreset(HitVfxLevel level)
{
	return HitVfxPresets()[static_cast<size_t>(level)];
}

bool SpawnHitVfx(ParticleSystem& particleSystem, const HitVfxPreset& preset, const DirectX::XMFLOAT3& contact,
	const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& swingDir, const Camera3D& cam)
{
	using namespace DirectX;

	const XMVECTOR camRight = cam.GetCamRight();
	const XMVECTOR camForward = cam.GetCamForward();

	const XMVECTOR normalDir = NormalizeOrFallback(XMLoadFloat3(&normal), XMVectorSet(0.f, 1.f, 0.f, 0.f));
	const XMVECTOR swingIn = XMLoadFloat3(&swingDir);
	const bool hasSwing = XMVectorGetX(XMVector3LengthSq(swingIn)) > 1e-8f;
	const XMVECTOR swing = hasSwing ? XMVector3Normalize(swingIn) : camRight;

	XMFLOAT3 start;
	XMStoreFloat3(&start, XMLoadFloat3(&contact) + normalDir * preset.pushOut);

	// slash: a screen effect, so the swing is flattened onto the screen plane: a swing toward / away from the camera
	// would otherwise shrink the long line to a dot. Core + glow: one direction (cone 0), drifting together
	const XMVECTOR screenSwing = swing - camForward * XMVectorGetX(XMVector3Dot(swing, camForward));
	XMFLOAT3 slashDir;
	XMStoreFloat3(&slashDir, NormalizeOrFallback(screenSwing, camRight));
	particleSystem.EmitLayerCone(preset.slashGlow, start, slashDir, 1, preset.slashDriftSpeed, 0.f);
	particleSystem.EmitLayerCone(preset.slashCore, start, slashDir, 1, preset.slashDriftSpeed, 0.f);

	// sparks + flash: unchanged behaviour (SpawnBurst pushes out by sparks.pushOut itself, zero swing = straight out)
	particleSystem.SpawnBurst(preset.sparks, contact, normal, swingDir);

	// dust: a physical spray, so the real 3D swing: out of the surface, leaning along the blade's direction
	if (preset.dustCount > 0)
	{
		XMFLOAT3 dustAxis;
		XMStoreFloat3(&dustAxis, NormalizeOrFallback(normalDir + swing * preset.dustSwingBias, normalDir));
		particleSystem.EmitLayerCone(preset.dust, start, dustAxis, preset.dustCount, preset.dustSpeed, preset.dustConeDeg);
	}

	return hasSwing;
}