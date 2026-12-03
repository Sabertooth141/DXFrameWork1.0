#include "GameScene.h"

#include <format>

#include "Material.h"
#include "MenuInput.h"
#include "SceneManager.h"
#include "TextRenderer.h"
#include "UIRenderer.h"
#include "UIStyle.h"

void GameScene::OnEnter()
{
	Scene::OnEnter();

}

void GameScene::OnUpdate(float deltaTime)
{
	// TEMP S2 test
	static const MenuInputReader menuInput;
	const MenuIntent intent = menuInput.ReadIntent(context.keyboard);
	if (intent.move != 0 || intent.isConfirm || intent.isBack)
	{
		context.textRenderer.Log("[Menu] move %d confirm %d back %d", intent.move, intent.isConfirm, intent.isBack);
	}
}

void GameScene::OnDrawUI(TextRenderer& text, UIRenderer& ui)
{
	Scene::OnDrawUI(text, ui);

	// TEMP S2 test
	ui.DrawRect({ 0.f, 480.f }, { UiStyle::screenWidth, 120.f }, UiStyle::paper);
	text.DrawScreen("PROJECT ICARUS", { UiStyle::screenWidth * 0.5f, 500.f }, UiStyle::ink,
		UiStyle::titleScale, TextAlign::Center);
	text.DrawScreen("QUEST CLEAR  タイム 04:12.35", { 80.f, 700.f }, UiStyle::beige, UiStyle::bodyScale);
	text.DrawScreen("ヒント：右クリックでコンボ２", { 80.f, 760.f }, UiStyle::dimText, UiStyle::smallScale);
}
