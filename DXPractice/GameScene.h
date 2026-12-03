#pragma once
#include "Scene.h"

class HealthComponent;
// サンプル用のゲームシーン
// プレイヤーと敵を配置し、プレイヤーのHPが0になったらResultへ移る
class GameScene : public Scene
{
public:
	using Scene::Scene;

	void OnEnter() override;
	void OnUpdate(float deltaTime) override;
	void OnDrawUI(TextRenderer& text, UIRenderer& ui) override;

private:
	enum class Outcome : uint8_t
	{
		NONE,
		WIN,
		LOSE
	};

	HealthComponent* FindHealth(ObjectTag tag) const;
	void Decide(Outcome inOutcome, const HealthComponent& dragonHealth);
	void LeaveToResult();

private:
	Outcome outcome = Outcome::NONE;
	float elapsedSec = 0.f;  // fight time: stops when decided, frozen by pause / edit mode
	float outcomeTimer = 0.f; // time since decided: lets the death animation read before the fade
	bool isLeaving = false;
};
