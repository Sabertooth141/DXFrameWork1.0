#include "DragonAI.h"

#include <imgui.h>

#include "ActionData.h"
#include "DragonStates.h"
#include "GameObject.h"
#include "HealthComponent.h"
#include "Keyboard.h"
#include "LocomotionComponent.h"
#include "Scene.h"
#include "TextRenderer.h"
#include "SkeletalAnimatorComponent.h"
#include "ActionController.h"
#include "DebugRenderer.h"

void DragonAI::Start()
{
	MonoBehavior::Start();

	animator = owner->GetComponent<SkeletalAnimatorComponent>();
	transform = owner->GetTransform();
	locomotion = owner->GetComponent<LocomotionComponent>();
	actionController = owner->GetComponent<ActionController>();
	if (!animator || !transform || !locomotion || !actionController)
	{
#ifndef NDEBUG
		textRenderer->Log("[DragonAI] %s: no animator / transform / locomotion / action controller, AI disabled", owner->GetName().c_str());
#endif
		SetEnabled(false);
		return;
	}

	hitVolume = owner->GetComponent<HitVolumeComponent>();
	animator->SetTimeScale(1.f);

#ifndef NDEBUG
	ValidateActionData();
#endif

	RegisterStates();
	BindHealthCallbacks();

	RequestStateTransition(StateID::CALM);
	ApplyPendingTransition();
}

void DragonAI::Update(float deltaTime)
{
	if (const GameObject* player = FindPlayer())
	{
		perception.Update(transform->GetPosition(), transform->GetRotation().y, player->GetTransform()->GetPosition(), deltaTime);
	}
	else
	{
		perception.ClearTarget();
	}
	selectorSpace.selfPos = transform->GetPosition();
	selectorSpace.selfYaw = transform->GetRotation().y;
	selectorSpace.arenaCenterXZ = locomotion->arenaCenterXZ;
	selectorSpace.arenaRadius = locomotion->arenaRadius;
	selectorSpace.bodyRadius = locomotion->bodyRadius;

	attackSelector.TickCooldowns(deltaTime);
	attackSelector.Evaluate(perception, currPhase, selectorSpace, deltaTime);

	CheckAnyStateTransition();

	stateMachine.Update(*this, deltaTime);

	ApplyPendingTransition();

	locomotion->ApplyLocomotion(deltaTime);

	wasDamaged = false;

#ifndef NDEBUG
	if (keyboard->KeyIsTriggered(VK_F5))
	{
		owner->GetComponent<HealthComponent>()->ApplyDamage(100, 0);
	}

	// force a stagger from the side the player stands on
	if (keyboard->KeyIsTriggered(VK_F6))
	{
		if (isInCombat && CanCurrentBeInterrupted(InterruptStateKind::STAGGER))
		{
			staggerDir = perception.hasTarget ? perception.sector : DirSector::FRONT;
			ForceStateTransition(StateID::HIT_REACT);
		}
		else
		{
			textRenderer->Log("[DragonAI] F6 stagger refused in %s%s", ToString(GetCurrStateID()), isInCombat ? "" : " (not in combat)");
		}
	}
#endif
}

bool DragonAI::RequestStateTransition(StateID nextStateID)
{
	return stateMachine.RequestTransition(*this, nextStateID);
}

bool DragonAI::RequestAttack(int attkIndex)
{
	if (attkIndex < 0 || attkIndex >= attackSelector.GetAttkCount())
	{
		return false;
	}

	// back off first
	const StateID targetStateID = attackSelector.GetOption(attkIndex).isBackOff ? StateID::BACK_HOP : StateID::ATTACK;
	if (!RequestStateTransition(targetStateID))
	{
		return false;
	}

	currAttkIndex = attkIndex;
	return true;
}

void DragonAI::OnHitDealt(const HitEvent& event)
{
	const StateID currStateID = GetCurrStateID();
	if (currStateID != StateID::ATTACK && currStateID != StateID::AIR_ATTACK)
	{
		return;
	}

	hasAttackHit = true;

#ifndef NDEBUG
	textRenderer->Log("[DragonAI] %s hit %s (%s)", event.hitboxGroup.c_str(),
	                  event.victim->GetName().c_str(), event.hurtboxName.c_str());
#endif
}

void DragonAI::EnterPhase2()
{
	currPhase = 2;
	isEnraging = false;
	currRecoverScale = phase2RecoverScale;
	animator->SetTimeScale(phase2TimeScale);
}

#ifndef NDEBUG
void DragonAI::DrawDebugUI()
{
	const std::string title = "DragonAI##" + owner->GetName();
	ImGui::Begin(title.c_str());

	ImGui::SeparatorText("State");
	// active path, top level first, with the time spent in each level
	const StatePath path = BuildStatePath(GetCurrStateID());
	for (size_t i = 0; i < maxStateDepth; i++)
	{
		if (i < path.count)
		{
			const int indent = static_cast<int>(i) * 2;
			ImGui::Text("%*s%-*s %7.2f s", indent, "", 20 - indent, ToString(path.ids[i]),
			            stateMachine.GetTimeInState(path.ids[i]));
		}
		else
		{
			ImGui::TextUnformatted(""); // keeps the rows below from jumping
		}
	}
	ImGui::Text("phase    %d %s", currPhase, isPhaseChangePending ? "(change PENDING)" : "");
	if (health)
	{
		ImGui::Text("hp floor %.0f", health->minHp);
	}
	ImGui::Text("strafe   %s %.1f m/s",
	            strafeMotion.GetPhase() == StrafeMotion::Phase::ACCEL ? "accel" : strafeMotion.GetPhase() == StrafeMotion::Phase::CRUISE ? "cruise" : strafeMotion.GetPhase() == StrafeMotion::Phase::SLOWDOWN ? "slowdown" : "-",
	            strafeMotion.GetSpeed());
	ImGui::Text("combat   %s", isInCombat ? "yes" : "no (intro pending)");
	ImGui::Text("enraging %s", isEnraging ? "yes" : "-");
	if (currAttkIndex >= 0)
	{
		ImGui::Text("attack   %s (%s)", attackSelector.GetOption(currAttkIndex).name.c_str(), hasAttackHit ? "hit" : "-");
	}

	ImGui::SeparatorText("Health Flags");
	if (health)
	{
		ImGui::Text("hp       %.0f / %.0f", health->GetCurrHp(), health->GetMaxHp());
		ImGui::Text("dead     %s", isDeathPending ? "PENDING" : "-");
		ImGui::Text("phase    %s", isPhaseChangePending ? "PENDING" : "-");
		ImGui::Text("stagger  %.1f / %.1f  (staggers %d)", staggerMeter, GetStaggerThreshold(), staggerCount);
		ImGui::Text("ready    %s", isStaggerPending ? "PENDING" : "-");
		if (hasStaggerContact)
		{
			ImGui::Text("last dir %s", ToString(staggerDir));
		}

		if (staggerDropReason)
		{
			ImGui::TextColored({1.f, 0.6f, 0.2f, 1.f}, "dropped  %s in %s", staggerDropReason, ToString(staggerDroppedIn));
		}
	}
	else
	{
		ImGui::TextDisabled("no HealthComponent");
	}

	ImGui::SeparatorText("Perception");
	if (perception.hasTarget)
	{
		ImGui::Text("distance %.2f m   (%s)", perception.distance, ToString(perception.band));
		ImGui::Text("angle    %+.1f deg (%s)", perception.angleDeg, ToString(perception.sector));
		ImGui::Text("velocity %.1f m/s", sqrtf(perception.targetVel.x * perception.targetVel.x +
			            perception.targetVel.z * perception.targetVel.z));
	}
	else
	{
		ImGui::TextDisabled("no target");
	}

	ImGui::SeparatorText("Back-off");
	const float tooCloseRange = attackSelector.GetTooCloseRange();
	if (tooCloseRange > 0.f)
	{
		ImGui::Text("too close range %.1f m (dist %.1f)%s", tooCloseRange, perception.distance,
		            attackSelector.GetSmallestMinRange() < 0.f ? " [empty sector]" : "");
	}
	else
	{
		ImGui::TextDisabled("too close range - (a usable move reaches 0 m)");
	}
	ImGui::Text("back-off pending %s", attackSelector.IsBackOffPending() ? "YES (turn held)" : "-");
	ImGui::Text("cornered  %s (back end %.1f / %.1f m)", attackSelector.IsCornered() ? "YES" : "no",
	            attackSelector.GetBackOffEndDist(), attackSelector.GetSpaceLimit(selectorSpace));

	ImGui::SeparatorText("Attacks");
	if (ImGui::BeginTable("attacks", 3, ImGuiTableFlags_SizingFixedFit))
	{
		const ImVec4 pickColor{0.3f, 1.f, 0.4f, 1.f};
		const ImVec4 validColor{1.f, 1.f, 1.f, 1.f};
		const ImVec4 rejectColor{0.55f, 0.55f, 0.55f, 1.f};

		for (int i = 0; i < attackSelector.GetAttkCount(); i++)
		{
			const AttackOption& option = attackSelector.GetOption(i);
			const AttackReject reject = attackSelector.GetReject(i);
			const bool isBest = i == attackSelector.GetBestAttkIndex();
			const ImVec4 color = isBest ? pickColor : reject == AttackReject::NONE ? validColor : rejectColor;

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextColored(color, "%s", option.name.c_str());
			ImGui::TableNextColumn();
			ImGui::TextColored(color, "p%d", option.priority);
			ImGui::TableNextColumn();

			switch (reject)
			{
			case AttackReject::NONE:
				ImGui::TextColored(color, isBest ? "<- pick" : "valid (lower priority)");
				break;
			case AttackReject::FOLLOW_UP_ONLY:
				ImGui::TextColored(color, "follow-up only");
				break;
			case AttackReject::TARGET:
				ImGui::TextColored(color, "no target");
				break;
			case AttackReject::PHASE:
				ImGui::TextColored(color, "phase %d", currPhase);
				break;
			case AttackReject::COOLDOWN:
				ImGui::TextColored(color, "cooldown %.1f s", attackSelector.GetCooldownLeft(i));
				break;
			case AttackReject::RANGE:
				ImGui::TextColored(color, "range %.1f (%.0f-%.0f)", perception.distance, option.minRange, option.maxRange);
				break;
			case AttackReject::SECTOR:
				ImGui::TextColored(color, "sector %s", ToString(perception.sector));
				break;
			case AttackReject::NOT_TOO_CLOSE:
				ImGui::TextColored(color, "not too close");
				break;
			case AttackReject::SPACE:
				ImGui::TextColored(color, "space (endpoint out of arena)");
				break;
			}
		}
		ImGui::EndTable();
	}

	ImGui::SeparatorText("Combo");
	if (const DragonState* attackState = stateMachine.GetState(StateID::ATTACK))
	{
		attackState->DrawDebugUI(*this);
	}

	// live tuning: copy values that feel right back into DragonPerception.h
	if (ImGui::CollapsingHeader("Perception tuning"))
	{
		ImGui::DragFloat("close max", &perception.closeMax, 0.1f, 0.f, perception.midMax, "%.1f m");
		ImGui::DragFloat("mid max", &perception.midMax, 0.1f, perception.closeMax, 50.f, "%.1f m");
		ImGui::DragFloat("front half", &perception.frontHalfDeg, 0.5f, 0.f, perception.backStartDeg, "%.0f deg");
		ImGui::DragFloat("back start", &perception.backStartDeg, 0.5f, perception.frontHalfDeg, 180.f, "%.0f deg");
		ImGui::DragFloat("distance hysteresis", &perception.distanceHysteresis, 0.05f, 0.f, 3.f, "%.2f m");
		ImGui::DragFloat("angle hysteresis", &perception.angleHysteresis, 0.5f, 0.f, 30.f, "%.0f deg");
	}

	ImGui::End();
}

void DragonAI::DrawDebugGizmos(DebugRenderer& debugRenderer) const
{
	perception.DrawDebug(debugRenderer, transform->GetPosition(), transform->GetRotation().y);

	attackSelector.DrawDebug(debugRenderer, perception, selectorSpace);

	if (const DragonState* state = stateMachine.GetState(GetCurrStateID()))
	{
		state->DrawDebug(*this, debugRenderer);
	}

	// pivot -> contact of the hit that filled the meter
	if (hasStaggerContact)
	{
		const DirectX::XMFLOAT3 pos = transform->GetPosition();
		const DirectX::XMFLOAT3 from{pos.x, staggerContactPoint.y, pos.z};
		const DirectX::XMFLOAT4 color = staggerDir == DirSector::FRONT
			                                ? DirectX::XMFLOAT4{0.2f, 1.f, 0.3f, 1.f}
			                                : staggerDir == DirSector::BACK
			                                ? DirectX::XMFLOAT4{1.f, 0.2f, 0.2f, 1.f}
			                                : DirectX::XMFLOAT4{1.f, 0.85f, 0.2f, 1.f};
		debugRenderer.DrawLine3D(from, staggerContactPoint, color);
	}
}

void DragonAI::ValidateActionData() const
{
	const std::vector<ActionDef>& actions = DragonActionData();
	bool isValid = true;

	for (const ActionDef& action : actions)
	{
		if (!animator->HasClip(action.clip))
		{
			textRenderer->Log("[DragonAI] action %s: clip %s is not loaded", action.name, action.clip);
			isValid = false;
		}
	}

	const std::vector<AttackOption>& options = DragonAttackData();
	const auto findOption = [&options](const std::string& name) -> const AttackOption*
	{
		for (const AttackOption& option : options)
		{
			if (option.name == name)
			{
				return &option;
			}
		}
		return nullptr;
	};

	for (const AttackOption& option : options)
	{
		const ActionDef* action = FindAction(actions, option.action);
		if (!action)
		{
			textRenderer->Log("[DragonAI] attack %s: no action named %s", option.name.c_str(), option.action.c_str());
			isValid = false;
		}

		for (const std::string& followUpName : option.followUps)
		{
			const AttackOption* followUp = findOption(followUpName);
			if (!followUp)
			{
				textRenderer->Log("[DragonAI] attack %s: no follow-up named %s", option.name.c_str(), followUpName.c_str());
				isValid = false;
				continue;
			}

			// markers and INTERRUPTED are matched by clip name, so a clip chained into itself can't be told apart
			const ActionDef* followUpAction = FindAction(actions, followUp->action);
			if (action && followUpAction && std::string_view(action->clip) == followUpAction->clip)
			{
				textRenderer->Log("[DragonAI] attack %s: follow-up %s plays the same clip %s", option.name.c_str(),
				                  followUpName.c_str(), action->clip);
				isValid = false;
			}
		}

		// a follow-up-only option nobody chains into can never play
		if (!option.isOpener)
		{
			const bool isReferenced = std::ranges::any_of(options, [&option](const AttackOption& other)
			{
				return std::ranges::find(other.followUps, option.name) != other.followUps.end();
			});
			if (!isReferenced)
			{
				textRenderer->Log("[DragonAI] attack %s: not an opener and no follow-up list names it", option.name.c_str());
				isValid = false;
			}
		}
	}

	assert(isValid && "dragon action/attack data has errors, see the on-screen log");
}
#endif

void DragonAI::RegisterStates()
{
	// groups: empty for now, the base class does nothing
	stateMachine.Register(StateID::INTRO, std::make_unique<DragonState>());
	stateMachine.Register(StateID::COMBAT, std::make_unique<DragonState>());
	stateMachine.Register(StateID::GROUND, std::make_unique<DragonState>());
	stateMachine.Register(StateID::NEUTRAL, std::make_unique<DragonState>());
	stateMachine.Register(StateID::ACTION, std::make_unique<DragonState>());
	stateMachine.Register(StateID::AIR, std::make_unique<DragonState>());

	// leaves
	stateMachine.Register(StateID::CALM, std::make_unique<DragonCalmState>());
	stateMachine.Register(StateID::TURN, std::make_unique<DragonTurnState>());
	stateMachine.Register(StateID::ROAR, std::make_unique<DragonRoarState>());
	stateMachine.Register(StateID::APPROACH, std::make_unique<DragonApproachState>());
	stateMachine.Register(StateID::IDLE, std::make_unique<DragonIdleState>());
	stateMachine.Register(StateID::ATTACK, std::make_unique<DragonAttackState>());
	stateMachine.Register(StateID::RECOVER, std::make_unique<DragonRecoverState>());
	stateMachine.Register(StateID::TAKE_OFF, std::make_unique<DragonSequenceClipState>("TakeOff", StateID::AIR_AIM));
	stateMachine.Register(StateID::AIR_AIM, std::make_unique<DragonAirAimState>());
	stateMachine.Register(StateID::LAND, std::make_unique<DragonSequenceClipState>("Land", StateID::TURN));
	stateMachine.Register(StateID::AIR_ATTACK, std::make_unique<DragonAirAttackState>());
	stateMachine.Register(StateID::AIR_RECOVER, std::make_unique<DragonAirRecoverState>());
	stateMachine.Register(StateID::DEAD, std::make_unique<DragonDeadState>());
	stateMachine.Register(StateID::HIT_REACT, std::make_unique<DragonHitReactState>());
	stateMachine.Register(StateID::BACK_HOP, std::make_unique<DragonBackHopState>());
}

void DragonAI::BindHealthCallbacks()
{
	health = owner->GetComponent<HealthComponent>();

	if (!health)
	{
		return;
	}

	health->minHp = health->GetMaxHp() * health->thresholdRatio;

	health->onDamaged = [this](float damage, float stagger, const HitEvent* hitEvent)
	{
		wasDamaged = true;

		if (GetCurrStateID() == StateID::HIT_REACT)
		{
			return;
		}

		const float threshold = GetStaggerThreshold();
		staggerMeter = (std::min)(staggerMeter + stagger, threshold);

		if (staggerMeter >= threshold && hitEvent)
		{
#ifndef NDEBUG
			const bool wasPending = isStaggerPending;
#endif

			isStaggerPending = true;
			staggerContactPoint = hitEvent->contactPoint;
			hasStaggerContact = true;
			staggerDir = perception.ClassifyPoint(transform->GetPosition(), transform->GetRotation().y, staggerContactPoint);

#ifndef NDEBUG
			if (!wasPending)
			{
				textRenderer->Log("[DragonAI] stagger ready: %s (meter %.1f/%.1f)", ToString(staggerDir), staggerMeter, threshold);
			}
#endif
		}
	};

	health->onThreasholdCrossed = [this]()
	{
		isPhaseChangePending = true;
	};

	health->onDeath = [this]()
	{
		isDeathPending = true;
	};
}

void DragonAI::CheckAnyStateTransition()
{
	// death check
	if (isDeathPending)
	{
		if (GetCurrStateID() != StateID::DEAD)
		{
			ForceStateTransition(StateID::DEAD);
		}
		return;
	}

	// phase change check
	if (isPhaseChangePending && isInCombat && CanCurrentBeInterrupted(InterruptStateKind::PHASE_CHANGE))
	{
		if (ForceStateTransition(StateID::TAKE_OFF))
		{
			isPhaseChangePending = false;
			BeginPhaseChange();
		}
		return;
	}

	// stagger
	if (isStaggerPending)
	{
		isStaggerPending = false;

		if (!isInCombat || !CanCurrentBeInterrupted(InterruptStateKind::STAGGER))
		{
#ifndef NDEBUG
			staggerDropReason = isInCombat ? "state refused" : "not in combat";
			staggerDroppedIn = GetCurrStateID();
			textRenderer->Log("[DragonAI] stagger dropped in %s (%s)", ToString(GetCurrStateID()), staggerDropReason);
#endif
			return;
		}

		if (ForceStateTransition(StateID::HIT_REACT))
		{
#ifndef NDEBUG
			const float usedThreshold = GetStaggerThreshold();
#endif

			staggerMeter = 0.f;
			staggerCount += 1;

#ifndef NDEBUG
			staggerDropReason = nullptr;
			textRenderer->Log("[DragonAI] stagger %s at %.1f, next threshold %.1f", ToString(staggerDir), usedThreshold,
			                  GetStaggerThreshold());
#endif
		}
	}
}

bool DragonAI::ForceStateTransition(StateID nextStateID)
{
	return stateMachine.ForceTransition(nextStateID);
}

bool DragonAI::CanCurrentBeInterrupted(InterruptStateKind kind) const
{
	const DragonState* currState = stateMachine.GetState(GetCurrStateID());
	return !currState || currState->CanBeInterrupted(kind);
}

void DragonAI::ApplyPendingTransition()
{
	if (!stateMachine.HasPendingTransition())
	{
		return;
	}

	if (!CarriesMotion(stateMachine.GetPendingStateID()))
	{
		strafeMotion.Reset();
	}

	stateMachine.ApplyPendingTransition(*this);
}

bool DragonAI::CarriesMotion(StateID id)
{
	switch (id)
	{
	case StateID::ATTACK:
	case StateID::RECOVER:
	case StateID::BACK_HOP:
	case StateID::AIR_ATTACK:
	case StateID::AIR_RECOVER:
		return true;
	default:
		return false;
	}
}

void DragonAI::BeginPhaseChange()
{
	isEnraging = true;

	if (health)
	{
		health->minHp = 0.f;
	}
}

const GameObject* DragonAI::FindPlayer() const
{
	const Scene* scene = owner->GetContext().currScene;
	if (!scene)
	{
		return nullptr;
	}

	for (const auto& object : scene->GetObjects())
	{
		if (object->GetTag() == ObjectTag::PLAYER && !scene->IsPendingDestroy(object.get()))
		{
			return object.get();
		}
	}

	return nullptr;
}
