#include "FloorMarkEmitter.h"

#include "GameContext.h"
#include "GameObject.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"

namespace
{
	const std::string floorMarkEvent = "FloorMark";
	constexpr float dustStartHeight = 0.05f; // just above the floor collision
}

void FloorMarkEmitter::AddPreset(const FloorMarkPreset& preset)
{
	presets.push_back(preset);
}

void FloorMarkEmitter::Start()
{
	MonoBehavior::Start();

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
}

void FloorMarkEmitter::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	if (!animator)
	{
		return;
	}

	for (const FiredAnimationEvent& event : animator->GetFiredEvents())
	{
		if (event.type != FiredEventType::MARKER || event.eventName != floorMarkEvent)
		{
			continue;
		}

		const auto it = std::find_if(presets.begin(), presets.end(), [&event](const FloorMarkPreset& preset)
		{
			return preset.name == event.param;
		});
		if (it == presets.end())
		{
#ifndef NDEBUG
			textRenderer->Log("[FloorMark] %s %s @%.2f: no preset '%s'", owner->GetName().c_str(),
			                  event.clipName.c_str(), event.timeSec, event.param.c_str());
#endif
			continue;
		}

		Fire(*it);
	}
}

void FloorMarkEmitter::Fire(const FloorMarkPreset& preset)
{
	GameContext& context = owner->GetContext();
	const DirectX::XMFLOAT3 pos = owner->GetTransform()->GetPosition();

	FloorMarkData mark = preset.mark;
	mark.centerXZ = {pos.x, pos.z};
	context.renderSys.AddFloorMark(mark);

	if (preset.dustCount > 0)
	{
		context.particleSys.EmitRing(preset.dust, {pos.x, dustStartHeight, pos.z}, preset.dustCount, preset.dustSpeed,
		                             preset.dustUpTiltDeg);
	}
}
