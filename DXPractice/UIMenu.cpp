#include "UiMenu.h"

#include <array>

#include "TextRenderer.h"
#include "UIRenderer.h"

namespace
{
	// backdrop: pairs of 45-degree lines, start x on the top edge
	constexpr std::array<float, 6> diagonalStartX = { -420.f, -392.f, 560.f, 584.f, 1010.f, 1032.f };
	constexpr float diagonalThickness = 1.5f;

	// selection underline
	constexpr float underlineWidth = 460.f;
	constexpr float underlineOffsetY = 30.f; // below the label's cap centre
	constexpr float underlineThickness = 2.f;
	constexpr float underlineDotSize = 6.f;

	constexpr float keyHintY = 1000.f;
}

namespace UiMenu
{
	void DrawBackdrop(UIRenderer& ui)
	{
		ui.DrawRect({ 0.f, 0.f }, { UIStyle::screenWidth, UIStyle::screenHeight }, UIStyle::menuScreen);

		for (const float startX : diagonalStartX)
		{
			ui.DrawLine({ startX, 0.f }, { startX + UIStyle::screenHeight, UIStyle::screenHeight }, diagonalThickness,
				UIStyle::decoLine);
		}
	}

	void DrawItems(TextRenderer& text, UIRenderer& ui, std::span<const std::string_view> items, int selectedIndex,
		const Layout& layout)
	{
		const float capCenterOffset = text.GetCapCenterOffset(layout.scale);

		for (int i = 0; i < static_cast<int>(items.size()); i++)
		{
			const float centerY = layout.firstCenterY + static_cast<float>(i) * layout.itemSpacing;
			text.DrawScreen(items[i], { layout.centerX, centerY - capCenterOffset }, UIStyle::text, layout.scale,
				TextAlign::Center);

			if (i != selectedIndex)
			{
				continue;
			}

			const float lineY = centerY + underlineOffsetY;
			const float left = layout.centerX - underlineWidth * 0.5f;
			const float right = layout.centerX + underlineWidth * 0.5f;
			ui.DrawLine({ left, lineY }, { right, lineY }, underlineThickness, UIStyle::text);

			const float dotTop = lineY - underlineDotSize * 0.5f;
			ui.DrawRect({ left - underlineDotSize, dotTop }, { underlineDotSize, underlineDotSize }, UIStyle::text);
			ui.DrawRect({ right, dotTop }, { underlineDotSize, underlineDotSize }, UIStyle::text);
		}
	}

	void DrawKeyHint(TextRenderer& text)
	{
		text.DrawScreen("W / S   選択        ENTER   決定", { UIStyle::screenWidth * 0.5f, keyHintY }, UIStyle::dimText,
			UIStyle::smallScale, TextAlign::Center);
	}

	int StepSelection(int selectedIndex, int move, int itemCount)
	{
		if (itemCount <= 0)
		{
			return 0;
		}

		return (selectedIndex + move % itemCount + itemCount) % itemCount;
	}

	std::string SpaceLetters(std::string_view text)
	{
		std::string spaced;
		spaced.reserve(text.size() * 2);

		for (size_t i = 0; i < text.size(); i++)
		{
			const char letter = text[i];
			if (letter == ' ')
			{
				spaced += "   "; // word gap: wider than the letter gap
				continue;
			}

			spaced += letter;
			if (i + 1 < text.size() && text[i + 1] != ' ')
			{
				spaced += ' ';
			}
		}

		return spaced;
	}
}