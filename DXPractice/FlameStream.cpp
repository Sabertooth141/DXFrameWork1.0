#include "FlameStream.h"

#include "DebugRenderer.h"
#include "FlamePresets.h"
#include "GameContext.h"
#include "GameObject.h"
#include "HitVolumeComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"

namespace
{
	const std::string breathStartEvent = "BreathStart";
	const std::string slowStartEvent = "SlowdownStart";
	const std::string slowEndEvent = "SlowdownEnd"; // slowdownEnd has to fire before stopemitt if theres any
	const std::string breathStopEvent = "BreathStop";

	constexpr int maxSpheresPerFrame = 8; // a hitch must not dump a burst of spheres
	constexpr size_t maxSpheres = 128;

	// debug
	constexpr DirectX::XMFLOAT4 sphereColor{1.f, 0.5f, 0.1f, 1.f};
	constexpr DirectX::XMFLOAT4 linkColor{1.f, 0.85f, 0.2f, 1.f};
	constexpr DirectX::XMFLOAT4 aimColor{0.2f, 0.9f, 1.f, 1.f};
	constexpr float aimLineLength = 1.5f;

	// tip a direction down by pitchRad, keeping its compass heading (elevation angle - pitch)
	DirectX::XMVECTOR PitchDown(DirectX::FXMVECTOR dir, float pitchRad)
	{
		using namespace DirectX;

		XMVECTOR flat = XMVectorSetY(dir, 0.f);
		const float flatLength = XMVectorGetX(XMVector3Length(flat));
		if (pitchRad == 0.f || flatLength < 1e-4f)
		{
			return dir; // straight up / down: no heading to keep
		}
		flat /= flatLength;

		const float elevation = atan2f(XMVectorGetY(dir), flatLength) - pitchRad;
		return flat * cosf(elevation) + XMVectorSet(0.f, 1.f, 0.f, 0.f) * sinf(elevation);
	}
}

void FlameStream::OnAttach(GameContext& context)
{
	MonoBehavior::OnAttach(context);

	particles = &context.particleSys;

	// now, not in Start: an inspector Save before the first tick must already keep the group
	hitVolume = owner->GetComponent<HitVolumeComponent>();
	assert(hitVolume && "FlameStream: add it after ApplyCharacterData (needs the HitVolumeComponent)");
	if (hitVolume)
	{
		hitVolume->DeclareRuntimeGroup(hitGroupName);
	}
}

void FlameStream::Start()
{
	MonoBehavior::Start();

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	if (!animator)
	{
		return;
	}

	mouthNode = animator->FindNodeIndex(mouthBone);
	aimNode = animator->FindNodeIndex(aimBone);

#ifndef NDEBUG
	if (mouthNode < 0 || aimNode < 0)
	{
		textRenderer->Log("[Flame] %s: bone '%s' or '%s' missing, breath disabled", owner->GetName().c_str(),
		                  mouthBone.c_str(), aimBone.c_str());
	}
#endif
}

void FlameStream::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	if (!animator || !hitVolume || mouthNode < 0 || aimNode < 0)
	{
		return;
	}

	HandleMarkers();

	DirectX::XMFLOAT3 mouthPos, aimDir;
	ReadMouth(mouthPos, aimDir);

	AgeSpheres(deltaTime); // first: new spheres come out already pre-aged
	if (isEmitting)
	{
		EmitSpheres(deltaTime, mouthPos, aimDir);
		EmitParticles(deltaTime, mouthPos, aimDir);
	}
	UpdateSphereShapes();

	lastMouthPos = mouthPos;
	lastAimDir = aimDir;
	hasLastMouth = true;

	// index every frame: an inspector Revert can renumber groups
	const int groupIndex = hitVolume->GetGroupIndex(hitGroupName);
	if (groupIndex < 0)
	{
#ifndef NDEBUG
		if (!hasLoggedMissingGroup)
		{
			textRenderer->Log("[Flame] %s: no hit group '%s' in the hit volume file", owner->GetName().c_str(),
			                  hitGroupName.c_str());
		}
#endif
		hasLoggedMissingGroup = true;
		return;
	}

	RebuildHitShapes(groupIndex);
	UpdateGroupActive(groupIndex);
}

#ifndef NDEBUG
void FlameStream::DrawDebugGizmos(DebugRenderer& debugRenderer) const
{
	using namespace DirectX;

	// hit spheres + link axes: the circles must always sit inside the visible fire
	for (size_t i = 0; i < spheres.size(); i++)
	{
		const FlameSphere& sphere = spheres[i];
		debugRenderer.DrawSphere3D(sphere.pos, sphere.radius * sphere.preset->hitRadiusScale, sphereColor);

		if (i > 0 && spheres[i - 1].streamId == sphere.streamId)
		{
			debugRenderer.DrawLine3D(spheres[i - 1].pos, sphere.pos, linkColor);
		}
	}

	// mouth + aim
	if (hasLastMouth)
	{
		XMFLOAT3 aimEnd;
		XMStoreFloat3(&aimEnd, XMLoadFloat3(&lastMouthPos) + XMLoadFloat3(&lastAimDir) * aimLineLength);
		debugRenderer.DrawLine3D(lastMouthPos, aimEnd, aimColor);
	}
}
#endif

void FlameStream::HandleMarkers()
{
	for (const FiredAnimationEvent& event : animator->GetFiredEvents())
	{
		if (event.type == FiredEventType::INTERRUPTED)
		{
			if (isEmitting && event.clipName == breathClip)
			{
				StopEmitting("interrupted");
			}
			continue;
		}

		if (event.eventName == slowStartEvent)
		{
			const FlamePreset* preset = FindFlamePreset(event.param);
			constexpr float minClipSpeedScale = 0.1f;
			if (preset->clipSpeedScale != 1.f)
			{
				restoreClipSpeed = animator->GetCurrPlaybackSpeed();
				slowedClipSpeed = restoreClipSpeed * (std::max)(preset->clipSpeedScale, minClipSpeedScale);
				animator->SetPlaybackSpeed(slowedClipSpeed);
				hasSlowedClip = true;
			}
		}

		if (event.eventName == breathStartEvent)
		{
			const FlamePreset* preset = FindFlamePreset(event.param);
			if (!preset)
			{
#ifndef NDEBUG
				textRenderer->Log("[Flame] %s %s @%.2f: no flame preset '%s'", owner->GetName().c_str(),
				                  event.clipName.c_str(), event.timeSec, event.param.c_str());
#endif
				continue;
			}
			StartEmitting(preset, event.clipName);
			continue;
		}

		if (event.eventName == breathStopEvent && isEmitting && event.clipName == breathClip)
		{
			StopEmitting("stop marker");
		}
	}

	// a breath never outlives its clip (same rule as the camera shake hold)
	if (isEmitting && (animator->GetCurrClipName() != breathClip || animator->IsFinished()))
	{
		StopEmitting("clip ended");
	}
}

void FlameStream::StartEmitting(const FlamePreset* preset, const std::string& clipName)
{
	isEmitting = true;
	activePreset = preset;
	breathClip = clipName;
	emitTimer = preset->emitIntervalSec; // first sphere is due on the marker frame
	currStreamId += 1; // never linked to an older tail

	// a new breath starts its own particle counts
	coreCarry = 0.f;
	bodyCarry = 0.f;
	emberCarry = 0.f;
	dustCarry = 0.f;

#ifndef NDEBUG
	textRenderer->Log("[Flame] %s start %s (%s)", owner->GetName().c_str(), preset->name, clipName.c_str());
#endif
}

void FlameStream::StopEmitting(const char* reason)
{
#ifndef NDEBUG
	textRenderer->Log("[Flame] %s stop %s: %s", owner->GetName().c_str(), breathClip.c_str(), reason);
#endif

	// back to the clip's own speed, only if it is still our slowed clip: a new clip (hit react, follow-up) set its own
	if (hasSlowedClip && animator->GetCurrClipName() == breathClip && animator->GetCurrPlaybackSpeed() == slowedClipSpeed)
	{
		animator->SetPlaybackSpeed(restoreClipSpeed);
	}
	hasSlowedClip = false;

	isEmitting = false;
	activePreset = nullptr;
	breathClip.clear();
}

void FlameStream::ReadMouth(DirectX::XMFLOAT3& outPos, DirectX::XMFLOAT3& outAimDir) const
{
	using namespace DirectX;

	XMVECTOR scale, rotation, position;
	XMMatrixDecompose(&scale, &rotation, &position, animator->GetNodeWorldMatrix(mouthNode));
	XMStoreFloat3(&outPos, position + XMVector3Rotate(XMLoadFloat3(&mouthOffset), rotation));

	XMMatrixDecompose(&scale, &rotation, &position, animator->GetNodeWorldMatrix(aimNode));
	const XMVECTOR localDir = XMVector3Normalize(XMLoadFloat3(&aimLocalDir));
	XMStoreFloat3(&outAimDir, XMVector3Normalize(XMVector3Rotate(localDir, rotation)));
}

void FlameStream::AgeSpheres(float deltaTime)
{
	for (FlameSphere& sphere : spheres)
	{
		sphere.ageSec += deltaTime;
	}

	std::erase_if(spheres, [](const FlameSphere& sphere)
	{
		return sphere.ageSec >= sphere.preset->sphereLifeSec;
	});
}

void FlameStream::EmitSpheres(float deltaTime, const DirectX::XMFLOAT3& mouthPos, const DirectX::XMFLOAT3& aimDir)
{
	using namespace DirectX;

	const float interval = (std::max)(activePreset->emitIntervalSec, 0.005f); // slider-safe
	const XMVECTOR fromPos = XMLoadFloat3(hasLastMouth ? &lastMouthPos : &mouthPos);
	const XMVECTOR toPos = XMLoadFloat3(&mouthPos);
	const XMVECTOR fromDir = XMLoadFloat3(hasLastMouth ? &lastAimDir : &aimDir);
	const XMVECTOR toDir = XMLoadFloat3(&aimDir);
	const float pitch = XMConvertToRadians(activePreset->aimPitchDeg);

	emitTimer += deltaTime;
	int emitted = 0;
	while (emitTimer >= interval && emitted < maxSpheresPerFrame)
	{
		emitTimer -= interval;
		emitted += 1;

		// due emitTimer seconds ago: where / which way the mouth was then
		const float preAgeSec = emitTimer;
		const float frameFraction = deltaTime > 0.f ? std::clamp(1.f - preAgeSec / deltaTime, 0.f, 1.f) : 1.f;
		const XMVECTOR dir = PitchDown(XMVector3Normalize(XMVectorLerp(fromDir, toDir, frameFraction)), pitch);

		FlameSphere sphere;
		XMStoreFloat3(&sphere.startPos, XMVectorLerp(fromPos, toPos, frameFraction));
		XMStoreFloat3(&sphere.startVel, dir * activePreset->speed);
		sphere.ageSec = preAgeSec;
		sphere.streamId = currStreamId;
		sphere.preset = activePreset;

		if (spheres.size() < maxSpheres)
		{
			spheres.push_back(sphere);
		}
	}

	// over the cap (long hitch): drop the rest instead of catching up next frame
	emitTimer = fmodf(emitTimer, interval);
}

void FlameStream::EmitParticles(float deltaTime, const DirectX::XMFLOAT3& mouthPos, const DirectX::XMFLOAT3& aimDir)
{
	using namespace DirectX;

	if (!particles)
	{
		return;
	}

	// same aim as the spheres, incl. the preset's extra pitch
	XMFLOAT3 dir;
	XMStoreFloat3(&dir, PitchDown(XMLoadFloat3(&aimDir), XMConvertToRadians(activePreset->aimPitchDeg)));
	const XMFLOAT3& fromPos = hasLastMouth ? lastMouthPos : mouthPos;

	particles->EmitLayerAlongPath(activePreset->core, coreCarry, fromPos, mouthPos, dir, activePreset->speed, deltaTime);
	particles->EmitLayerAlongPath(activePreset->body, bodyCarry, fromPos, mouthPos, dir, activePreset->speed, deltaTime,
	                              &activePreset->flameEmbers);
	particles->EmitLayerAlongPath(activePreset->embers, emberCarry, fromPos, mouthPos, dir, activePreset->speed, deltaTime);
	particles->EmitLayerAlongPath(activePreset->flameDust, dustCarry, fromPos, mouthPos, dir, activePreset->speed, deltaTime);
}

void FlameStream::UpdateSphereShapes()
{
	using namespace DirectX;

	for (FlameSphere& sphere : spheres)
	{
		const FlamePreset& preset = *sphere.preset;

		// p = p0 + v0 * (1 - e^(-k t)) / k   (k -> 0: plain t, constant speed)
		const float drag = preset.body.drag;
		const float travel = drag > 1e-4f ? (1.f - expf(-drag * sphere.ageSec)) / drag : sphere.ageSec;
		XMVECTOR pos = XMLoadFloat3(&sphere.startPos) + XMLoadFloat3(&sphere.startVel) * travel;
		pos = XMVectorSetY(pos, (std::max)(0.f, XMVectorGetY(pos))); // slide along the floor
		XMStoreFloat3(&sphere.pos, pos);

		// ease-out growth, same curve as the particle size
		const float lifeT = std::clamp(sphere.ageSec / preset.sphereLifeSec, 0.f, 1.f);
		const float growT = 1.f - (1.f - lifeT) * (1.f - lifeT);
		sphere.radius = preset.sphereStartRadius + (preset.sphereEndRadius - preset.sphereStartRadius) * growT;
	}
}


void FlameStream::RebuildHitShapes(int groupIndex)
{
	using namespace DirectX;

	hitVolume->ClearRuntimeShapes(groupIndex);

	for (size_t i = 0; i < spheres.size(); i++)
	{
		const FlameSphere& sphere = spheres[i];
		const float hitRadius = sphere.radius * sphere.preset->hitRadiusScale;

		XMFLOAT3 moveDir;
		XMStoreFloat3(&moveDir, XMVector3Normalize(XMLoadFloat3(&sphere.startVel)));

		hitVolume->AddRuntimeShape(groupIndex, {sphere.pos, sphere.pos, hitRadius, hitRadius}, moveDir);

		// link to the previous sphere of the same breath, unless something jumped
		if (i == 0)
		{
			continue;
		}
		const FlameSphere& prev = spheres[i - 1];
		if (prev.streamId != sphere.streamId)
		{
			continue;
		}

		const float linkLength = XMVectorGetX(XMVector3Length(XMLoadFloat3(&sphere.pos) - XMLoadFloat3(&prev.pos)));
		if (linkLength > sphere.preset->maxLinkLength)
		{
			continue;
		}

		const float prevHitRadius = prev.radius * prev.preset->hitRadiusScale;
		hitVolume->AddRuntimeShape(groupIndex, {prev.pos, sphere.pos, prevHitRadius, hitRadius}, moveDir);
	}
}


void FlameStream::UpdateGroupActive(int groupIndex)
{
	const bool shouldBeActive = isEmitting || !spheres.empty();
	if (shouldBeActive != hitVolume->IsGroupActive(hitGroupName))
	{
		hitVolume->SetGroupActive(hitGroupName, shouldBeActive);
	}
}
