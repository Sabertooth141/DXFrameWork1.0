#pragma once
#include <span>
#include <string>
#include <string_view>

#include "UIStyle.h"

class TextRenderer;
class UIRenderer;

// NieR-style menu screens: shared drawing for Title and Result (state stays in each scene)
namespace UiMenu
{
	struct Layout
	{
		float centerX = UIStyle::screenWidth * 0.5f;
		float firstCenterY = 680.f; // middle of the first label's capitals
		float itemSpacing = 84.f;
		float scale = UIStyle::bodyScale;
	};

	// slate background with faint diagonals (the arcs come later as an image)
	void DrawBackdrop(UIRenderer& ui);

	// labels centred on layout.centerX; the selected one gets the underline with end dots
	void DrawItems(TextRenderer& text, UIRenderer& ui, std::span<const std::string_view> items, int selectedIndex,
		const Layout& layout = {});

	void DrawKeyHint(TextRenderer& text);

	// up / down with wrap-around
	int StepSelection(int selectedIndex, int move, int itemCount);

	// "GAME OVER" -> "G A M E   O V E R" (TextRenderer has no letter spacing)
	std::string SpaceLetters(std::string_view text);
}