#include "HitVfxPresets.h"

#include "VfxAtlas.h"

namespace
{
	// first looks: only width / length / life change per level. Copy as C++ writes complete layers over these calls
	ParticleLayerDesc SlashLayer(float widthStart, float widthEnd, float lengthSec, float lifeSec)
	{
		return {
			.shape = ParticleShape::STREAK,
			.ratePerSec = 0.f,
			.speedScaleMin = 0.95f,
			.speedScaleMax = 1.05f,
			.sideJitter = 0.f,
			.spawnRadius = 0.f,
			.lifeMinSec = lifeSec * 0.85f,
			.lifeMaxSec = lifeSec,
			.sizeStart = widthStart,
			.sizeEnd = widthEnd,
			.streakLengthSec = lengthSec,
			.drag = 14.f,
			.gravity = 0.f,
			.rotationSpeedMaxDeg = 0.f,
			.colorStart = {1.f, 1.f, 1.f, 1.f},
			.colorMid = {1.f, 0.92f, 0.75f, 0.9f},
			.colorEnd = {1.f, 0.6f, 0.3f, 0.f},
			.colorMidT = 0.3f,
			.erosion = 0.f,
			.floorFadeHeight = 0.f,
			.floorSpread = 0.f,
			.isFloorColliding = false,
			.atlas = VfxAtlasId::SLASH,
			.atlasCellMin = 0,
			.atlasCellMax = VfxAtlasCellCount(VfxAtlasId::SLASH) - 1,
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
			.colorStart = {0.6f, 0.56f, 0.5f, 0.85f}, // lit dust: rgb = albedo, a = opacity
			.colorMid = {0.55f, 0.51f, 0.46f, 0.6f},
			.colorEnd = {0.5f, 0.47f, 0.43f, 0.f},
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

	std::array<HitVfxPreset, hitVfxLevelCount> BuildHitVfxPresets()
	{
		return {
			{
				{
					.name = "light",
					.slash = SlashLayer(5.9f, 5.25f, 0.05f, 0.14f), // light: quad width = whole cell (core ~5 % of it)
					.slashCount = 1,
					.slashSpeed = 26.f,
					.slashSpreadDeg = 4.f,
					.sparks = {.count = 9, .minSpeed = 5.f, .maxSpeed = 10.f, .flashRadius = 0.15f},
					.dust = DustLayer(0.14f, 0.4f, 0.9f),
					.dustCount = 3,
					.dustSpeed = 2.f,
					.dustConeDeg = 45.f,
					.dustSwingBias = 0.5f,
					.pushOut = 0.15f,
				},
				{
					.name = "medium",
					.slash = SlashLayer(1.2f, 0.35f, 0.06f, 0.16f), // medium
					.slashCount = 1,
					.slashSpeed = 32.f,
					.slashSpreadDeg = 5.f,
					.sparks = {}, // BurstDesc defaults: 14 sparks, flash 0.18 m
					.dust = DustLayer(0.18f, 0.55f, 1.1f),
					.dustCount = 5,
					.dustSpeed = 2.5f,
					.dustConeDeg = 50.f,
					.dustSwingBias = 0.5f,
					.pushOut = 0.15f,
				},
				{
					.name = "heavy",
					.slash = SlashLayer(1.6f, 0.45f, 0.07f, 0.18f), // heavy
					.slashCount = 2,
					.slashSpeed = 38.f,
					.slashSpreadDeg = 9.f,
					.sparks = {.count = 22, .minSpeed = 7.f, .maxSpeed = 15.f, .maxLifeSec = 0.42f, .flashRadius = 0.26f, .flashLifeSec = 0.08f},
					.dust = DustLayer(0.22f, 0.75f, 1.3f),
					.dustCount = 8,
					.dustSpeed = 3.2f,
					.dustConeDeg = 60.f,
					.dustSwingBias = 0.5f,
					.pushOut = 0.18f,
				},
			}
		};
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
                 const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& swingDir, const DirectX::XMFLOAT3& fallbackSwingDir)
{
	using namespace DirectX;

	const XMVECTOR normalDir = NormalizeOrFallback(XMLoadFloat3(&normal), XMVectorSet(0.f, 1.f, 0.f, 0.f));
	const XMVECTOR swingIn = XMLoadFloat3(&swingDir);
	const bool hasSwing = XMVectorGetX(XMVector3LengthSq(swingIn)) > 1e-8f;
	const XMVECTOR swing = NormalizeOrFallback(hasSwing ? swingIn : XMLoadFloat3(&fallbackSwingDir), normalDir);

	XMFLOAT3 start;
	XMStoreFloat3(&start, XMLoadFloat3(&contact) + normalDir * preset.pushOut);

	// slash: along the swing, half before / half after the contact (lead = half its length in time)
	if (preset.slashCount > 0)
	{
		XMFLOAT3 slashAxis;
		XMStoreFloat3(&slashAxis, swing);
		particleSystem.EmitLayerCone(preset.slash, start, slashAxis, preset.slashCount, preset.slashSpeed,
		                             preset.slashSpreadDeg, preset.slash.streakLengthSec * 0.5f);
	}

	// sparks + flash: unchanged behaviour (SpawnBurst pushes out by sparks.pushOut itself, zero swing = straight out)
	particleSystem.SpawnBurst(preset.sparks, contact, normal, swingDir);

	// dust: out of the surface, leaning along the swing (knocked off in the blade's direction)
	if (preset.dustCount > 0)
	{
		XMFLOAT3 dustAxis;
		XMStoreFloat3(&dustAxis, NormalizeOrFallback(normalDir + swing * preset.dustSwingBias, normalDir));
		particleSystem.EmitLayerCone(preset.dust, start, dustAxis, preset.dustCount, preset.dustSpeed, preset.dustConeDeg);
	}

	return hasSwing;
}
