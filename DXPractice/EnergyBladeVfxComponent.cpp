#include "EnergyBladeVfxComponent.h"

#include "GameObject.h"
#include "HitVolumeComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"
#include "VfxRenderer.h"

namespace
{
	const std::string bladeOnEvent = "BladeOn";
	const std::string bladeOffEvent = "BladeOff";

	constexpr float tipTaperLength = 0.12f; // u behind the current tip that narrows to a point (~3 of 28 sections)
	constexpr float spineWidthScale = 0.55f; // spine side narrower than the edge side

	// look
	constexpr float scanlineSpeed = 2.5f; // stripes per second scrolling towards the tip
	constexpr float hologramFreqA = 23.f; // rad/s, two unrelated rates: the dip pattern never visibly repeats
	constexpr float hologramFreqB = 37.f;
	constexpr float igniteFlickerFreq = 95.f; // rad/s, fast stutter while growing / retracting

	// glitch
	constexpr float glitchMinSec = 0.05f;
	constexpr float glitchMaxSec = 0.17f;
	constexpr float glitchChance = 0.3f;
	constexpr float glitchMaxOffset = 0.17f; // m sideways
	constexpr int glitchMinSections = 2;
	constexpr int glitchMaxSections = 3;

	float BladeHalfWidth(float u)
	{
		constexpr float baseEndU = 0.22f;
		if (u < baseEndU)
		{
			return 0.18f + 0.24f * (u / baseEndU);
		}
		return 0.42f * powf((std::max)(0.f, 1.f - (u - baseEndU) / (1.f - baseEndU)), 1.3f);
	}

	// hologram shimmer always, ignite stutter only while the length is changing
	float BladeIntensity(const EnergyBlade& blade)
	{
		const float t = blade.bladeTime;
		const float hologram = 0.9f + 0.1f * sinf(hologramFreqA * t) * sinf(hologramFreqB * t);
		const float ignite = blade.extend0Or1 < 1.f ? 0.5f + 0.5f * fabsf(sinf(igniteFlickerFreq * t)) : 1.f;
		return hologram * ignite;
	}
}

void EnergyBladeVfxComponent::AddBlade(const EnergyBladeDesc& desc)
{
	EnergyBlade blade;
	blade.desc = desc;
	blade.currEdgeSide = desc.edgeSide;
	blades.push_back(std::move(blade));
}

void EnergyBladeVfxComponent::Start()
{
	MonoBehavior::Start();

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	hitVolume = owner->GetComponent<HitVolumeComponent>();

#ifndef NDEBUG
	if (!animator || !hitVolume)
	{
		textRenderer->Log("[Blade] %s: needs a skeletal animator and a hit volume, blades off", owner->GetName().c_str());
	}
#endif
}

void EnergyBladeVfxComponent::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	if (!animator || !hitVolume)
	{
		return;
	}

	HandleMarkers();

	for (EnergyBlade& blade : blades)
	{
		// lerp to grow
		const float rate = blade.isOn
			                   ? 1.f / (std::max)(blade.desc.growSec, 1e-4f)
			                   : -1.f / (std::max)(blade.desc.shrinkSec, 1e-4f);
		blade.extend0Or1 = std::clamp(blade.extend0Or1 + rate * deltaTime, 0.f, 1.f);

		if (blade.extend0Or1 <= 0.f)
		{
			blade.bladeTime = 0.f;
			blade.glitchTimer = 0.f;
			blade.glitchCount = 0;
			continue;
		}

		blade.bladeTime += deltaTime;
		UpdateGlitch(blade, deltaTime);
		blade.intensity = BladeIntensity(blade);
		BuildStrip(blade);
	}
}

void EnergyBladeVfxComponent::DrawVFX(VfxRenderer& vfxRenderer) const
{
	for (const EnergyBlade& blade : blades)
	{
		DrawBlade(vfxRenderer, blade);
	}
}

void EnergyBladeVfxComponent::HandleMarkers()
{
	for (const FiredAnimationEvent& event : animator->GetFiredEvents())
	{
		if (event.type == FiredEventType::INTERRUPTED)
		{
			for (EnergyBlade& blade : blades)
			{
				if (blade.isOn && event.clipName == blade.clip)
				{
					TurnOff(blade, "interrupted");
				}
			}
			continue;
		}

		const bool isOnEvent = event.eventName == bladeOnEvent;
		if (!isOnEvent && event.eventName != bladeOffEvent)
		{
			continue;
		}

		EnergyBlade* blade = FindBlade(event.param);
		if (!blade)
		{
#ifndef NDEBUG
			textRenderer->Log("[Blade] %s %s @%.2f: no blade '%s'", owner->GetName().c_str(), event.clipName.c_str(),
			                  event.timeSec, event.param.c_str());
#endif
			continue;
		}

		if (isOnEvent)
		{
			TurnOn(*blade, event.clipName);
		}
		else if (blade->isOn && event.clipName == blade->clip)
		{
			TurnOff(*blade, "off marker");
		}
	}

	// a blade never outlives its clip 
	const std::string& currClip = animator->GetCurrClipName();
	for (EnergyBlade& blade : blades)
	{
		if (blade.isOn && (currClip != blade.clip || animator->IsFinished()))
		{
			TurnOff(blade, "clip ended");
		}
	}
}

void EnergyBladeVfxComponent::TurnOn(EnergyBlade& blade, const std::string& clipName)
{
	const std::vector<std::string>& mirrored = blade.desc.mirroredClips;
	const bool isMirrored = std::find(mirrored.begin(), mirrored.end(), clipName) != mirrored.end();

	blade.isOn = true;
	blade.clip = clipName;
	blade.currEdgeSide = isMirrored ? -blade.desc.edgeSide : blade.desc.edgeSide;

#ifndef NDEBUG
	textRenderer->Log("[Blade] %s on %s (%s)", owner->GetName().c_str(), blade.desc.name.c_str(), clipName.c_str());
#endif
}

void EnergyBladeVfxComponent::TurnOff(EnergyBlade& blade, const char* reason)
{
#ifndef NDEBUG
	textRenderer->Log("[Blade] %s off %s (%s): %s", owner->GetName().c_str(), blade.desc.name.c_str(),
	                  blade.clip.c_str(), reason);
#endif

	blade.isOn = false; // extend01 runs down in LateUpdate: retract, not a cut
	blade.clip.clear();
}

void EnergyBladeVfxComponent::UpdateGlitch(EnergyBlade& blade, float localDeltaTime)
{
	blade.glitchTimer -= localDeltaTime;
	if (blade.glitchTimer > 0.f)
	{
		return; // current window (glitched or clean) still holds
	}

	blade.glitchTimer = RandomRange(glitchMinSec, glitchMaxSec);
	blade.glitchCount = 0;

	if (RandomRange(0.f, 1.f) >= glitchChance)
	{
		return; // clean window
	}

	const int sections = (std::max)(1, blade.desc.sections);
	const int count = std::uniform_int_distribution<int>(glitchMinSections, glitchMaxSections)(rng);
	blade.glitchCount = (std::min)(count, sections);
	blade.glitchFirst = std::uniform_int_distribution<int>(0, sections - blade.glitchCount)(rng);
	blade.glitchOffset = RandomRange(-glitchMaxOffset, glitchMaxOffset);
}

float EnergyBladeVfxComponent::RandomRange(float minVal, float maxVal)
{
	return std::uniform_real_distribution<float>(minVal, maxVal)(rng);
}

void EnergyBladeVfxComponent::BuildStrip(EnergyBlade& blade)
{
	using namespace DirectX;

	const HitShape* shape = hitVolume->FindShape(blade.desc.shapeName);
	if (!shape || shape->nodeIndex < 0)
	{
#ifndef NDEBUG
		if (!blade.hasLoggedMissingShape)
		{
			textRenderer->Log("[Blade] %s: hit shape '%s' missing or not on a bone, blade '%s' hidden",
			                  owner->GetName().c_str(), blade.desc.shapeName.c_str(), blade.desc.name.c_str());
		}
#endif

		blade.hasLoggedMissingShape = true;
		blade.edgePoints.clear();
		blade.spinePoints.clear();
		return;
	}

	// same maths as HitVolumeComponent::UpdateWorldShapes
	// the hit volume updates its world shapes after LateUpdate
	XMVECTOR scale, rotation, position;
	XMMatrixDecompose(&scale, &rotation, &position, animator->GetNodeWorldMatrix(shape->nodeIndex));

	// calculated from bone local matrix
	const XMVECTOR start = position + XMVector3Rotate(XMLoadFloat3(&shape->desc.localCenterA), rotation);
	const XMVECTOR end = position + XMVector3Rotate(XMLoadFloat3(&shape->desc.localCenterB), rotation);

	// flat side along the bone's local Y: the sideways swing leads with the edge
	const XMVECTOR lateral = XMVector3Rotate(XMVectorSet(0.f, 1.f, 0.f, 0.f), rotation) * blade.currEdgeSide;
	XMStoreFloat3(&blade.lateralDir, lateral);

	// drawn length: ease out while growing (fast start, soft arrival), ease in while retracting
	const float remaining = 1.f - blade.extend0Or1;
	const float tipU = 1.f - remaining * remaining;

	const int sections = (std::max)(1, blade.desc.sections);
	blade.edgePoints.resize(sections + 1);
	blade.spinePoints.resize(sections + 1);

	for (int i = 0; i <= sections; i++)
	{
		const float u = tipU * static_cast<float>(i) / static_cast<float>(sections);

		// while growing the tip sits inside the wide part of the profile: narrow the last stretch so it stays pointed
		const float tipTaper = std::clamp((tipU - u) / tipTaperLength, 0.f, 1.f);
		const float halfWidth = BladeHalfWidth(u) * tipTaper;

		const XMVECTOR center = XMVectorLerp(start, end, u);
		XMStoreFloat3(&blade.edgePoints[i], center + lateral * halfWidth);
		XMStoreFloat3(&blade.spinePoints[i], center - lateral * (halfWidth * spineWidthScale));
	}
}

void EnergyBladeVfxComponent::DrawBlade(VfxRenderer& vfxRenderer, const EnergyBlade& blade) const
{
	using namespace DirectX;

	const size_t rows = blade.edgePoints.size();
	if (blade.extend0Or1 <= 0.f || rows < 2)
	{
		return;
	}

	const XMFLOAT4 params{0.f, 0.f, 0.f, blade.desc.floorFadeHeight};
	XMFLOAT4 color = blade.desc.color;
	color.w *= blade.intensity;

	// frac(u * 34 - phase) repeats every 1.0 of phase: wrapping keeps the number small (float precision)
	const XMFLOAT4 style{vfxShadeBlade, fmodf(blade.bladeTime * scanlineSpeed, 1.f), 0.f, 0.f};

	const XMVECTOR glitchShift = XMLoadFloat3(&blade.lateralDir) * blade.glitchOffset;
	const int glitchEnd = blade.glitchFirst + blade.glitchCount; // count 0 = empty band
	const float sectionCount = static_cast<float>(rows - 1);

	for (size_t i = 0; i + 1 < rows; i++)
	{
		const int section = static_cast<int>(i);
		const bool isGlitched = section >= blade.glitchFirst && section < glitchEnd;
		const XMVECTOR shift = isGlitched ? glitchShift : XMVectorZero();

		// real u along a -> b: scanlines stay fixed to the blade while it grows
		const float u0 = blade.tipU * static_cast<float>(i) / sectionCount;
		const float u1 = blade.tipU * static_cast<float>(i + 1) / sectionCount;

		VFXVertex spineA{{}, color, {u0, -1.f}, params, style};
		VFXVertex edgeA{{}, color, {u0, 1.f}, params, style};
		VFXVertex edgeB{{}, color, {u1, 1.f}, params, style};
		VFXVertex spineB{{}, color, {u1, -1.f}, params, style};
		XMStoreFloat3(&spineA.pos, XMLoadFloat3(&blade.spinePoints[i]) + shift);
		XMStoreFloat3(&edgeA.pos, XMLoadFloat3(&blade.edgePoints[i]) + shift);
		XMStoreFloat3(&edgeB.pos, XMLoadFloat3(&blade.edgePoints[i + 1]) + shift);
		XMStoreFloat3(&spineB.pos, XMLoadFloat3(&blade.spinePoints[i + 1]) + shift);
		vfxRenderer.AddVertexQuad(spineA, edgeA, edgeB, spineB);
	}
}

EnergyBlade* EnergyBladeVfxComponent::FindBlade(const std::string& name)
{
	for (EnergyBlade& blade : blades)
	{
		if (blade.desc.name == name)
		{
			return &blade;
		}
	}
	return nullptr;
}
