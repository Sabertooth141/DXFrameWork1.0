#include "GameScene.h"

#include <format>

#include "HealthComponent.h"
#include "Material.h"
#include "MenuInput.h"
#include "SceneManager.h"
#include "TextRenderer.h"
#include "UIRenderer.h"
#include "UIStyle.h"

namespace
{
	constexpr const char* resultSceneName = "Result";
	constexpr const char* fallbackSceneName = "Title"; // until Result is registered

	// how long the death reads before the fade
	constexpr float winHoldSec = 3.f;  // dragon's death clip
	constexpr float loseHoldSec = 2.5f; // player's knockdown lands and settles

	constexpr float resultExitSec = 1.5f; // slow fade out of the fight
	constexpr float resultEnterSec = 0.8f;
}

void GameScene::OnEnter()
{
	Scene::OnEnter();

	context.globalContext.result = {};
}

void GameScene::OnUpdate(float deltaTime)
{
	Scene::OnUpdate(deltaTime);

	if (outcome != Outcome::NONE)
	{
		outcomeTimer += deltaTime;

		const float holdSec = outcome == Outcome::WIN ? winHoldSec : loseHoldSec;
		if (!isLeaving && outcomeTimer >= holdSec)
		{
			LeaveToResult();
		}
		return;
	}

	elapsedSec += deltaTime;

	const HealthComponent* playerHealth = FindHealth(ObjectTag::PLAYER);
	const HealthComponent* dragonHealth = FindHealth(ObjectTag::ENEMY);
	if (!playerHealth || !dragonHealth)
	{
		return;
	}

	if (dragonHealth->IsDead())
	{
		Decide(Outcome::WIN, *dragonHealth);
	}
	else if (playerHealth->IsDead())
	{
		Decide(Outcome::LOSE, *dragonHealth);
	}
}

void GameScene::OnDrawUI(TextRenderer& text, UIRenderer& ui)
{
	Scene::OnDrawUI(text, ui);
}

HealthComponent* GameScene::FindHealth(ObjectTag tag) const
{
	for (const auto& object : GetObjects())
	{
		if (object->GetTag() == tag && !IsPendingDestroy(object.get()))
		{
			return object->GetComponent<HealthComponent>();
		}
	}

	return nullptr;
}

void GameScene::Decide(Outcome inOutcome, const HealthComponent& dragonHealth)
{
	outcome = inOutcome;
	outcomeTimer = 0.f;

	GameResult& result = context.globalContext.result;
	result.hasResult = true;
	result.isWin = outcome == Outcome::WIN;
	result.elapsedSec = elapsedSec;
	result.targetHpRatio = dragonHealth.GetMaxHp() > 0.f ? dragonHealth.GetCurrHp() / dragonHealth.GetMaxHp() : 0.f;

#ifndef NDEBUG
	context.textRenderer.Log("[Game] %s at %.2f s, target hp %.0f%%", result.isWin ? "WIN" : "LOSE",
		result.elapsedSec, result.targetHpRatio * 100.f);
#endif
}

void GameScene::LeaveToResult()
{
	isLeaving = true;

	const char* target = resultSceneName;
	if (!context.sceneManager->IsRegistered(target))
	{
#ifndef NDEBUG
		context.textRenderer.Log("[Game] '%s' not registered, going to '%s'", target, fallbackSceneName);
#endif
		target = fallbackSceneName;
	}

	context.sceneManager->RequestChange(target, resultExitSec, resultEnterSec);
}
