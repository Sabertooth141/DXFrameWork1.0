#include "ResultScene.h"

#include <array>
#include <cassert>
#include <cstdio>
#include <string_view>

#include "SceneManager.h"
#include "TextRenderer.h"
#include "UiMenu.h"
#include "UIRenderer.h"
#include "UIStyle.h"

namespace
{
	constexpr std::string_view winTitle = "SIMULATION COMPLETE";
	constexpr std::string_view loseTitle = "SIMULATION TERMINATED";
	constexpr std::string_view noDataTitle = "NO SIMULATION DATA"; // opened from the editor without a fight

	constexpr auto loadingSceneName = "Loading";
	constexpr auto gameSceneName = "Game";
	constexpr auto titleSceneName = "Title";
	constexpr float leaveExitSec = 0.5f;
	constexpr float loadingEnterSec = 0.25f;
	constexpr float titleEnterSec = 0.5f;

	constexpr std::array<std::string_view, 2> itemLabels = { "Retry Simulation", "Return to Title Screen" };

	// layout (1920x1080)
	constexpr float titleCenterY = 300.f;
	constexpr float reportFirstCenterY = 460.f;
	constexpr float reportRowSpacing = 52.f;
	constexpr float reportHalfWidth = 260.f; // label column starts / value column ends this far from the centre
	constexpr UiMenu::Layout menuLayout{ .firstCenterY = 700.f };

	std::string FormatTime(float seconds)
	{
		const int minutes = static_cast<int>(seconds / 60.f);
		const float remainder = seconds - static_cast<float>(minutes) * 60.f;

		char buffer[16];
		snprintf(buffer, sizeof(buffer), "%02d:%05.2f", minutes, remainder);
		return buffer;
	}

	std::string FormatPercent(float ratio)
	{
		char buffer[8];
		snprintf(buffer, sizeof(buffer), "%d%%", static_cast<int>(ratio * 100.f + 0.5f));
		return buffer;
	}
}

void ResultScene::OnEnter()
{
	Scene::OnEnter();

	const GameResult& result = context.globalContext.result;
	if (!result.hasResult)
	{
		titleText = UiMenu::SpaceLetters(noDataTitle);
		return;
	}

	titleText = UiMenu::SpaceLetters(result.isWin ? winTitle : loseTitle);

	rows.push_back({ "Elapsed Time", FormatTime(result.elapsedSec) });
	if (result.isWin)
	{
		rows.push_back({ "Target Status", "Neutralized" });
	}
	else
	{
		rows.push_back({ "Target Integrity", FormatPercent(result.targetHpRatio) });
	}
}

void ResultScene::OnUpdate(float deltaTime)
{
	Scene::OnUpdate(deltaTime);

	// fading in from the fight / out to the next scene
	if (context.sceneManager->IsTransitioning())
	{
		return;
	}

	static_assert(itemLabels.size() == static_cast<size_t>(ResultItem::COUNT), "one label per ResultItem");

	const MenuIntent intent = menuInput.ReadIntent(context.keyboard);
	selectedIndex = UiMenu::StepSelection(selectedIndex, intent.move, static_cast<int>(itemLabels.size()));

	if (intent.isBack)
	{
		selectedIndex = static_cast<int>(ResultItem::TITLE);
	}

	if (intent.isConfirm)
	{
		Confirm(static_cast<ResultItem>(selectedIndex));
	}
}

void ResultScene::Confirm(ResultItem item)
{
	switch (item)
	{
	case ResultItem::RETRY:
		// through Loading like a fresh start: warm caches, so it only shows the quick log
		context.globalContext.loadingTargetScene = gameSceneName;
		context.sceneManager->RequestChange(loadingSceneName, leaveExitSec, loadingEnterSec);
		break;
	case ResultItem::TITLE:
		context.sceneManager->RequestChange(titleSceneName, leaveExitSec, titleEnterSec);
		break;
	default:
		assert(false && "ResultScene::Confirm: unhandled item");
		break;
	}
}

void ResultScene::OnDrawUI(TextRenderer& text, UIRenderer& ui)
{
	Scene::OnDrawUI(text, ui);

	UiMenu::DrawBackdrop(ui);

	const float titleTop = titleCenterY - text.GetCapCenterOffset(UIStyle::headingScale);
	text.DrawScreen(titleText, { UIStyle::screenWidth * 0.5f, titleTop }, UIStyle::paper, UIStyle::headingScale,
		TextAlign::Center);

	DrawReport(text);
	UiMenu::DrawItems(text, ui, itemLabels, selectedIndex, menuLayout);
	UiMenu::DrawKeyHint(text);
}

void ResultScene::DrawReport(TextRenderer& text) const
{
	const float centerX = UIStyle::screenWidth * 0.5f;
	const float capCenterOffset = text.GetCapCenterOffset(UIStyle::smallScale);

	for (size_t i = 0; i < rows.size(); i++)
	{
		const float top = reportFirstCenterY + static_cast<float>(i) * reportRowSpacing - capCenterOffset;
		text.DrawScreen(rows[i].label, { centerX - reportHalfWidth, top }, UIStyle::dimText, UIStyle::smallScale);
		text.DrawScreen(rows[i].value, { centerX + reportHalfWidth, top }, UIStyle::paper, UIStyle::smallScale,
			TextAlign::Right);
	}
}