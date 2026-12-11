#include "HealthComponent.h"

#include "ActionController.h"
#include "ActionData.h"
#include "GameContext.h"
#include "GameObject.h"
#include "HitVolumeComponent.h"
#include "TextRenderer.h"

HealthComponent::HealthComponent(float inMaxHip) : currHp(inMaxHip), maxHp(inMaxHip)
{
}

void HealthComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	textRenderer = &context.textRenderer;
}

void HealthComponent::OnHitTaken(const HitEvent& event)
{
	if (!event.attacker)
	{
		return;
	}

	const HitVolumeComponent* attackerVolume = event.attacker->GetComponent<HitVolumeComponent>();
	if (!attackerVolume)
	{
		return;
	}

	const HitGroup* group = nullptr;
	for (const HitGroup& hitGroup : attackerVolume->GetGroups())
	{
		if (hitGroup.name == event.hitboxGroup)
		{
			group = &hitGroup;
			break;
		}
	}

	if (!group)
	{
		return;
	}

	const ActionController* attackerActions = event.attacker->GetComponent<ActionController>();
	const ActionDef* action = attackerActions ? attackerActions->GetCurrAction() : nullptr;
	const float actionDamageScale = action ? action->damageScale : 1.f;
	const float actionStaggerScale = action ? action->staggerScale : 1.f;

	const float damage = attackerVolume->baseDamage * group->damageScale * actionDamageScale;
	const float stagger = attackerVolume->baseStagger * group->staggerScale * actionStaggerScale;

#ifndef NDEBUG
	if (textRenderer)
	{
		textRenderer->Log("[Hit] %s %s/%s -> %s: dmg %.2f x %.2f x %.2f = %.2f, stg %.2f x %.2f x %.2f = %.2f",
			event.attacker->GetName().c_str(), action ? action->name : "-", group->name.c_str(),
			owner->GetName().c_str(),
			attackerVolume->baseDamage, group->damageScale, actionDamageScale, damage,
			attackerVolume->baseStagger, group->staggerScale, actionStaggerScale, stagger);
	}
#endif
	
	ApplyDamage(damage, stagger, &event);
}

void HealthComponent::ApplyDamage(float damage, float stagger, const HitEvent* hitEvent)
{
	if (isDead)
	{
		return;
	}

	const float floorHp = std::min(minHp, currHp);
	currHp = std::max(currHp - damage, floorHp);

	if (onDamaged)
	{
		onDamaged(damage, stagger, hitEvent);
	}

	if (!isThreasholdCrossed && currHp <= maxHp * thresholdRatio)
	{
		isThreasholdCrossed = true;
		if (onThreasholdCrossed)
		{
			onThreasholdCrossed();
		}
	}

	if (currHp <= 0.f)
	{
		isDead = true;
		if (onDeath)
		{
			onDeath();
		}
	}
}

float HealthComponent::ApplyRecovery(float inRecover)
{
	if (isDead || inRecover <= 0.f)
	{
		return 0.f;
	}

	const float before = currHp;
	currHp = (std::min)(currHp + inRecover, maxHp);
	return currHp - before;
}

void HealthComponent::Reset()
{
	currHp = maxHp;
	isThreasholdCrossed = false;
	isDead = false;
}

void HealthComponent::SetHpRatio(float ratio)
{
	currHp = maxHp * std::clamp(ratio, 0.f, 1.f);
}
