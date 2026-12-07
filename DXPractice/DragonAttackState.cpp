#include <imgui.h>
#include <string>

#include "ActionController.h"
#include "ActionData.h"
#include "DebugRenderer.h"
#include "DragonAI.h"
#include "DragonStates.h"
#include "LocomotionComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"
#include "TransformComponent.h"

void DragonAttackState::Enter(DragonAI& ai)
{
	chainCount = 0;
	lastDecision = ComboDecision::NONE;
	decisionChainCount = 0;
	StartAttack(ai, ai.GetCurrAttkIndex());
}

void DragonAttackState::Update(DragonAI& ai, float deltaTime)
{
	ActionController& actionController = ai.GetActionController();
	actionController.Tick();

	if (!isPlaying)
	{
		ai.RequestStateTransition(StateID::IDLE);
		return;;
	}

	if (actionController.DidCancelOpenThisFrame() && TryChain(ai))
	{
		return;
	}

	if (isTracking && ai.GetAnimator().WasMarkerFired(trackEndEvent))
	{
		isTracking = false; // lock attk dir
	}

	UpdateMotion(ai, deltaTime);

	const Perception& perception = ai.GetPerception();
	if (isTracking && perception.hasTarget)
	{
		const float yaw = ai.GetTransform().GetRotation().y;
		ai.GetLocomotion().SetFacing(yaw + DirectX::XMConvertToRadians(perception.angleDeg),
		                             DirectX::XMConvertToRadians(option->trackSpeedDeg));
	}

	if (actionController.IsFinished())
	{
		ai.RequestStateTransition(StateID::RECOVER);
	}
}

void DragonAttackState::Exit(DragonAI& ai)
{
	ai.GetActionController().Stop();
}

#ifndef NDEBUG
void DragonAttackState::DrawDebug(const DragonAI& ai, DebugRenderer& debugRenderer) const
{
	// facing line: yellow while tracking, red once locked
	constexpr float length = 8.f;
	const DirectX::XMFLOAT3 pos = ai.GetTransform().GetPosition();
	const float yaw = ai.GetTransform().GetRotation().y;
	const DirectX::XMFLOAT3 from{pos.x, pos.y + 0.1f, pos.z};
	const DirectX::XMFLOAT3 to{from.x + sinf(yaw) * length, from.y, from.z + cosf(yaw) * length};
	const DirectX::XMFLOAT4 color = isTracking ? DirectX::XMFLOAT4{1.f, 0.9f, 0.1f, 1.f} : DirectX::XMFLOAT4{1.f, 0.2f, 0.2f, 1.f};
	debugRenderer.DrawLine3D(from, to, color);
}

void DragonAttackState::DrawDebugUI(const DragonAI& ai) const
{
	const DragonAttackSelector& selector = ai.GetAttackSelector();

	if (ai.GetCurrStateID() == StateID::ATTACK)
	{
		ImGui::Text("chain    %d / %d", chainCount, maxChainLength);
		ImGui::Text("window   %s", ai.GetActionController().IsCancelOpen() ? "opened" : "not yet");
	}
	else
	{
		ImGui::TextDisabled("not attacking, last combo:");
	}

	switch (lastDecision)
	{
	case ComboDecision::NONE:
		if (option && option->followUps.empty())
		{
			ImGui::Text("decision finisher (no follow-ups)");
		}
		else
		{
			ImGui::Text("decision -");
		}
		break;
	case ComboDecision::PICKED:
		ImGui::Text("decision picked %s at %d/%d", selector.GetOption(selector.GetFollowUpPickIndex()).name.c_str(),
		            decisionChainCount, maxChainLength);
		break;
	case ComboDecision::LINKED:
		ImGui::Text("decision linked -> %s at %d/%d", option ? option->name.c_str() : "?", decisionChainCount,
		            maxChainLength);
		break;
	default:
		ImGui::Text("decision ended: %s at %d/%d", ToString(lastDecision), decisionChainCount, maxChainLength);
		break;
	}

	// snapshot only belongs to this combo when PickFollowUp ran for the last decision
	if (lastDecision != ComboDecision::PICKED && lastDecision != ComboDecision::NOTHING_VALID)
	{
		return;
	}

	if (ImGui::BeginTable("followUps", 3, ImGuiTableFlags_SizingFixedFit))
	{
		const ImVec4 pickColor{0.3f, 1.f, 0.4f, 1.f};
		const ImVec4 rejectColor{0.55f, 0.55f, 0.55f, 1.f};

		for (const FollowUpCandidate& candidate : selector.GetFollowUpCandidates())
		{
			const AttackOption& candidateOption = selector.GetOption(candidate.index);
			const bool isPick = candidate.index == selector.GetFollowUpPickIndex();
			const ImVec4 color = isPick ? pickColor : candidate.reject == AttackReject::NONE ? ImVec4{1.f, 1.f, 1.f, 1.f} : rejectColor;

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextColored(color, "%s", candidateOption.name.c_str());
			ImGui::TableNextColumn();
			ImGui::TextColored(color, "p%d", candidateOption.priority);
			ImGui::TableNextColumn();
			if (isPick)
			{
				ImGui::TextColored(color, "<- pick");
			}
			else if (candidate.reject == AttackReject::RANGE)
			{
				ImGui::TextColored(color, "range (%.0f-%.0f)", candidateOption.minRange, candidateOption.maxRange);
			}
			else
			{
				ImGui::TextColored(color, "%s", ToString(candidate.reject));
			}
		}
		ImGui::EndTable();
	}
}
#endif

void DragonAttackState::StartAttack(DragonAI& ai, int attkIndex)
{
	isPlaying = false;
	isTracking = false;
	ai.ClearAttackHit();

	DragonAttackSelector& selector = ai.GetAttackSelector();
	option = &selector.GetOption(attkIndex);
	ai.SetCurrAttkIndex(attkIndex);

	selector.StartCooldown(attkIndex);

	// ease old motion in case chained after motion
	ai.GetStrafeMotion().BeginSlowdown();

	chainCount += 1;

	const ActionDef* actionDef = FindAction(DragonActionData(), option->action);
	isPlaying = actionDef && ai.GetActionController().Play(*actionDef, actionDef->fadeInSec, option->startTimeSec);
	isTracking = isPlaying && option->trackSpeedDeg > 0.f && ai.GetAnimator().HasEvent(actionDef->clip, trackEndEvent);
}

bool DragonAttackState::TryChain(DragonAI& ai)
{
	if (option->followUps.empty())
	{
		return false;
	}

	decisionChainCount = chainCount;

	if (option->isLinkedFollowUp)
	{
		const int linkedIndex = ai.GetAttackSelector().GetLinkedFollowUp(ai.GetCurrAttkIndex());
		if (linkedIndex >= 0)
		{
			lastDecision = ComboDecision::LINKED;
			StartAttack(ai, linkedIndex);
			return true;
		}
	}

	int nextIndex = -1;

	if (chainCount >= maxChainLength)
	{
		lastDecision = ComboDecision::MAX_CHAIN;
	}
	else if (ai.IsPhaseChangePending())
	{
		// dont delay the enrage by more attacks
		lastDecision = ComboDecision::PHASE_PENDING;
	}
	else
	{
		nextIndex = ai.GetAttackSelector().PickFollowUp(ai.GetCurrAttkIndex(), ai.GetPerception(), ai.GetCurrPhase(), ai.GetSelectorSpace());
		if (nextIndex >= 0)
		{
			lastDecision = ComboDecision::PICKED;
		}
		else
		{
			lastDecision = ComboDecision::NOTHING_VALID;
		}
	}

	if (lastDecision != ComboDecision::PICKED)
	{
#ifndef NDEBUG
		ai.textRenderer->Log("[DragonAI] combo %s ended: %s (%d/%d)", option->name.c_str(), ToString(lastDecision),
		                     chainCount, maxChainLength);
#endif
		return false; // clip plays out, then RECOVER as before
	}

#ifndef NDEBUG
	const char* fromName = option->name.c_str();
#endif

	StartAttack(ai, nextIndex);

#ifndef NDEBUG
	ai.textRenderer->Log("[DragonAI] combo %s -> %s (%d/%d)", fromName, option->name.c_str(), chainCount, maxChainLength);
#endif

	return true;
}

void DragonAttackState::UpdateMotion(DragonAI& ai, float deltaTime)
{
	StrafeMotion& strafeMotion = ai.GetStrafeMotion();
	const AttackMotion& motion = option->attackMotion;

	if (motion.IsActive())
	{
		SkeletalAnimatorComponent& animator = ai.GetAnimator();
		if (animator.WasMarkerFired(motion.startEvent))
		{
			strafeMotion.Begin(motion.speed, motion.forward, ai.GetTransform().GetRotation().y, motion.accelSec,
			                   motion.slowdownSec);
		}
		if (!motion.endEvent.empty() && animator.WasMarkerFired(motion.endEvent))
		{
			strafeMotion.BeginSlowdown();
		}
	}

	const float speed = strafeMotion.Update(deltaTime);
	if (speed > 0.f)
	{
		ai.GetLocomotion().SetMove(strafeMotion.GetDir(), speed);
	}
}
