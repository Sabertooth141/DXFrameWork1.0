#include "TitleScene.h"

#include <array>
#include <cassert>
#include <filesystem>
#include <string_view>

#include "SceneManager.h"
#include "TextRenderer.h"
#include "TextureCache.h"
#include "UiMenu.h"
#include "UIRenderer.h"
#include "UIStyle.h"
#include "Win.h"

namespace
{
	const std::wstring logoPath = L"../../assets/ui/title.png";
	const float imgScale = 0.5f;
	constexpr std::string_view fallbackTitle = "PROJECT ICARUS";

	// START: through the loading screen into the game
	constexpr auto loadingSceneName = "Loading";
	constexpr auto gameSceneName = "Game";
	constexpr float startExitSec = 0.5f;
	constexpr float loadingEnterSec = 0.25f;

	constexpr std::array<std::string_view, 2> itemLabels = {"Start Simulation", "Quit"};

	// layout (1920x1080)
	constexpr float logoCenterY = 380.f;
	constexpr UiMenu::Layout menuLayout{.firstCenterY = 700.f};
}

void TitleScene::OnEnter()
{
	Scene::OnEnter();

	if (std::filesystem::exists(logoPath))
	{
		logoImage = TextureCache::Load(context.renderer, logoPath, false);
	}
#ifndef NDEBUG
	else
	{
		context.textRenderer.Log("[Title] no logo at %ls, drawing the title as text", logoPath.c_str());
	}
#endif
}

void TitleScene::OnUpdate(float deltaTime)
{
	Scene::OnUpdate(deltaTime);

	// fading in from Result / out to the game
	if (context.sceneManager->IsTransitioning())
	{
		return;
	}

	static_assert(itemLabels.size() == static_cast<size_t>(TitleItem::COUNT), "one label per TitleItem");

	const MenuIntent intent = menuInput.ReadIntent(context.keyboard);
	selectedIndex = UiMenu::StepSelection(selectedIndex, intent.move, static_cast<int>(itemLabels.size()));

	if (intent.isBack)
	{
		selectedIndex = static_cast<int>(TitleItem::QUIT);
	}

	if (intent.isConfirm)
	{
		Confirm(static_cast<TitleItem>(selectedIndex));
	}
}

void TitleScene::Confirm(TitleItem item)
{
	switch (item)
	{
	case TitleItem::START:
		context.globalContext.loadingTargetScene = gameSceneName;
		context.sceneManager->RequestChange(loadingSceneName, startExitSec, loadingEnterSec);
		break;
	case TitleItem::QUIT:
		PostQuitMessage(0);
		break;
	default:
		assert(false && "TitleScene::Confirm: unhandled item");
		break;
	}
}

void TitleScene::OnDrawUI(TextRenderer& text, UIRenderer& ui)
{
	Scene::OnDrawUI(text, ui);

	UiMenu::DrawBackdrop(ui);
	DrawLogo(text, ui);
	UiMenu::DrawItems(text, ui, itemLabels, selectedIndex, menuLayout);
	UiMenu::DrawKeyHint(text);
}

void TitleScene::DrawLogo(TextRenderer& text, UIRenderer& ui) const
{
	if (logoImage)
	{
		const DirectX::XMFLOAT2 size = UIRenderer::GetImageSize(logoImage);
		ui.DrawImage(logoImage, {(UIStyle::screenWidth - size.x * imgScale) * 0.5f, logoCenterY - size.y * imgScale * 0.5f},
		             {size.x * imgScale, size.y * imgScale}, {1.f, 1.f, 1.f, 1.f});
		return;
	}

	const float titleTop = logoCenterY - text.GetCapCenterOffset(UIStyle::headingScale);
	text.DrawScreen(UiMenu::SpaceLetters(fallbackTitle), {UIStyle::screenWidth * 0.5f, titleTop}, UIStyle::text,
	                UIStyle::headingScale, TextAlign::Center);
}
