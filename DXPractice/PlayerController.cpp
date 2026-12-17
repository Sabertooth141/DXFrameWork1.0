#include "PlayerController.h"

#include <imgui.h>

#include "ActionController.h"
#include "CameraController.h"
#include "GameContext.h"
#include "GameObject.h"
#include "Gamepad.h"
#include "HealthComponent.h"
#include "HitstopComponent.h"
#include "HitVolumeComponent.h"
#include "Keyboard.h"
#include "LocomotionComponent.h"
#include "Mouse.h"
#include "PlayerStates.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"
#include "RecoveryComponent.h"

namespace
{
	constexpr int maxTransitionsPerFrame = 4;
}

void PlayerController::Awake()
{
	MonoBehavior::Awake();

	cam = &owner->GetContext().cam3D;
}

void PlayerController::Start()
{
	MonoBehavior::Start();

	locomotion = owner->GetComponent<LocomotionComponent>();
	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	actionController = owner->GetComponent<ActionController>();
	if (!locomotion || !animator || !actionController)
	{
#ifndef NDEBUG
		textRenderer->Log("[PlayerController] %s: needs LocomotionComponent and SkeletalAnimatorComponentand ActionController, controller disabled",
			owner->GetName().c_str());
#endif
		SetEnabled(false);
		return;
	}

	hitVolume = owner->GetComponent<HitVolumeComponent>();
	hitstop = owner->GetComponent<HitstopComponent>();
	recovery = owner->GetComponent<RecoveryComponent>();

	health = owner->GetComponent<HealthComponent>();
	if (health)
	{
		health->onDamaged = [this](float, float, const HitEvent* event)
			{
				if (hitstop)
				{
					hitstop->Cancel();
				}

				isKnockdownPending = true;
				hitDir = {};
				if (!event)
				{
					return;
				}

				const DirectX::XMFLOAT3 pos = owner->GetTransform()->GetPosition();
				DirectX::XMFLOAT3 source = event->contactPoint;
				float dx = source.x - pos.x;
				float dz = source.z - pos.z;

				if (dx * dx + dz * dz < 0.01f && event->attacker)
				{
					source = event->attacker->GetTransform()->GetPosition();
					dx = source.x - pos.x;
					dz = source.z - pos.z;
				}

				const float lengthSq = dx * dx + dz * dz;
				if (lengthSq > 1e-6f)
				{
					const float invLength = 1.f / sqrtf(lengthSq);
					hitDir = { dx * invLength, 0.f, dz * invLength };
				}
			};

		//health->onDeath = [this]()
		//{
		//	health->Reset();
		//};
	}

	RegisterStates();
#ifndef NDEBUG
	for (const std::unique_ptr<PlayerState>& state : states)
	{
		if (state)
		{
			state->Validate(*this);
		}
	}
#endif

	CameraController* cam = owner->GetComponent<CameraController>();
	if (cam)
	{
		cam->ResetCamera();
	}

	GetState(currStateID)->Enter(*this);
}

void PlayerController::Update(float deltaTime)
{
	const PlayerIntent intent = inputReader.ReadIntent(owner->GetContext());

#ifndef NDEBUG
	debugIntent = intent;
#endif

	float localTimeScale = 1.f;
	if (hitstop)
	{
		localTimeScale = hitstop->Tick(deltaTime);
	}

	if (localTimeScale <= 0.f)
	{
		GetState(currStateID)->OnFrozen(*this, intent);
		locomotion->ApplyLocomotion(0.f);
		return;
	}

	// for when restarting from hitstop
	const float localDeltaTime = deltaTime * localTimeScale;

	if (isKnockdownPending)
	{
		isKnockdownPending = false;
		ForceState(PlayerStateID::KNOCKDOWN, true);
	}

	if (pendingStateID == noState)
	{
		GetState(currStateID)->Update(*this, intent, localDeltaTime);
	}

	ApplyPendingTransition(intent, localDeltaTime);

	ApplyRootMotion();
	locomotion->ApplyLocomotion(localDeltaTime);
}

#ifndef NDEBUG
void PlayerController::DrawDebugUI()
{
	const std::string title = "Player##" + owner->GetName();
	ImGui::Begin(title.c_str());

	ImGui::SeparatorText("State");
	ImGui::Text("state    %s", ToString(currStateID));
	if (pendingStateID != noState)
	{
		ImGui::TextColored({ 1.f, 0.6f, 0.2f, 1.f }, "pending  %s%s", ToString(pendingStateID), isPendingRunNow ? " (run now)" : "");
	}
	ImGui::Text("knockdn  %s", isKnockdownPending ? "PENDING" : "-");

	const TransformComponent& transform = GetTransform();
	const DirectX::XMFLOAT3 pos = transform.GetPosition();
	ImGui::Text("pos      %.2f %.2f %.2f", pos.x, pos.y, pos.z);
	ImGui::Text("yaw      %.0f deg", DirectX::XMConvertToDegrees(transform.GetRotation().y));

	ImGui::SeparatorText("Animation");
	ImGui::Text("clip     %s%s", animator->GetCurrClipName().c_str(), animator->IsFading() ? " (fading)" : "");
	ImGui::Text("time     %.2f / %.2f s", animator->GetCurrClipTime(), animator->GetCurrClipLength());
	ImGui::Text("scale    %.2f x hitstop %.2f", animator->GetTimeScale(), animator->GetHitstopScale());
	if (animator->IsExtractingRootMove())
	{
		ImGui::Text("root     %.2f m moved", animator->GetExtractedMoveTotal());
	}

	ImGui::SeparatorText("Input");
	{
		const GameContext& context = owner->GetContext();
		const Gamepad& pad = context.gamepad;
		ImGui::Text("device   %s", ToString(context.activeDevice));
		ImGui::Text("pad      %s", pad.IsConnected() ? "connected" : "-");
		if (pad.IsConnected())
		{
			const DirectX::GamePad::State& padState = pad.GetState();
			ImGui::Text("LS       %+.2f %+.2f", padState.thumbSticks.leftX, padState.thumbSticks.leftY);
			ImGui::Text("RS       %+.2f %+.2f", padState.thumbSticks.rightX, padState.thumbSticks.rightY);
			ImGui::Text("LT RT    %.2f %.2f", padState.triggers.left, padState.triggers.right);
			ImGui::Text("btn      %s%s%s%s%s%s",
				padState.IsAPressed() ? "A " : "", padState.IsBPressed() ? "B " : "",
				padState.IsXPressed() ? "X " : "", padState.IsYPressed() ? "Y " : "",
				padState.IsLeftShoulderPressed() ? "LB " : "", padState.IsRightShoulderPressed() ? "RB " : "");
		}
	}
	ImGui::Text("move     %+.2f %+.2f%s", debugIntent.moveDir.x, debugIntent.moveDir.z, debugIntent.isSprinting ? " (sprint)" : "");

	ImGui::SeparatorText("Health");
	if (health)
	{
		ImGui::Text("hp       %.0f / %.0f", health->GetCurrHp(), health->GetMaxHp());
	}
	if (hitVolume)
	{
		int hurtboxCount = 0;
		int enabledCount = 0;
		for (const HitShape& shape : hitVolume->GetShapes())
		{
			if (shape.desc.role == HitVolumeRole::HURTBOX)
			{
				hurtboxCount += 1;
				if (shape.isEnabled)
				{
					enabledCount += 1;
				}
			}
		}
		ImGui::Text("hurtbox  %d / %d on", enabledCount, hurtboxCount);
	}

	ImGui::SeparatorText("Hitstop");
	if (hitstop)
	{
		ImGui::Text("left     %.3f s", hitstop->GetRemainingSec());
		ImGui::Text("anim     x%.2f", hitstop->GetAnimScale());
		if (hitstop->GetControllerScale() <= 0.f)
		{
			ImGui::TextColored({ 1.f, 0.4f, 0.4f, 1.f }, "controller    ASLEEP");
		}
		else
		{
			ImGui::Text("controller    x%.2f", hitstop->GetControllerScale());
		}
		if (hitstop->GetLastActionName())
		{
			ImGui::Text("last     %s %.2f s", hitstop->GetLastActionName(), hitstop->GetLastTriggerSec());
		}
	}
	else
	{
		ImGui::TextDisabled("no HitstopComponent");
	}

	ImGui::SeparatorText(ToString(currStateID));
	GetState(currStateID)->DrawDebugUI(*this);

	ImGui::End();
}
#endif

void PlayerController::RequestAction(ActionButton button, const DirectX::XMFLOAT3& dir, bool isLateChain, MoveEntry entry)
{
	if (RequestState(PlayerStateID::ACTION))
	{
		actionRequest = { button, dir, isLateChain, entry };
	}
}

TransformComponent& PlayerController::GetTransform() const
{
	return *owner->GetTransform();
}

bool PlayerController::RequestState(PlayerStateID nextID, bool isRunNow)
{
	if (pendingStateID != noState)
	{
#ifndef NDEBUG
		textRenderer->Log("[PlayerController] %s ignored, %s already pending", ToString(nextID), ToString(pendingStateID));
#endif
		return false;
	}

	pendingStateID = nextID;
	isPendingRunNow = isRunNow;
	return true;
}

void PlayerController::ForceState(PlayerStateID nextID, bool isRunNow)
{
	pendingStateID = nextID;
	isPendingRunNow = isRunNow;
}

bool PlayerController::IsDead() const
{
	return health && health->IsDead();
}

void PlayerController::RegisterStates()
{
	states[static_cast<size_t>(PlayerStateID::LOCOMOTION)] = std::make_unique<PlayerLocomotionState>();
	states[static_cast<size_t>(PlayerStateID::ACTION)] = std::make_unique<PlayerActionState>();
	states[static_cast<size_t>(PlayerStateID::KNOCKDOWN)] = std::make_unique<PlayerKnockdownState>();
}

PlayerState* PlayerController::GetState(PlayerStateID id) const
{
	if (id >= PlayerStateID::COUNT)
	{
		return nullptr;
	}

	return states[static_cast<size_t>(id)].get();
}

void PlayerController::ApplyPendingTransition(const PlayerIntent& intent, float deltaTime)
{
	for (int i = 0; i < maxTransitionsPerFrame && pendingStateID != noState; i++)
	{
		const PlayerStateID nextId = pendingStateID;
		const bool isRunNow = isPendingRunNow;
		pendingStateID = noState;
		isPendingRunNow = false;

		GetState(currStateID)->Exit(*this);
		currStateID = nextId;
		GetState(currStateID)->Enter(*this);

		if (isRunNow)
		{
			GetState(currStateID)->Update(*this, intent, deltaTime);
		}
	}

	assert(pendingStateID == noState && "player states keep requesting each other");
}

void PlayerController::ApplyRootMotion()
{
	const DirectX::XMFLOAT3& delta = animator->GetRootMoveDelta();
	const float scale = actionController->GetRootMotionScale();
	locomotion->AddMove({ delta.x * scale, 0.f, delta.z * scale });
}