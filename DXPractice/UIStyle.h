#pragma once
#include <DirectXMath.h>

#include "WindowSettings.h"

namespace UIStyle
{
	// ui text renderer: one big font, smaller sizes are drawn scaled down (scaling up blurs)
	inline constexpr auto fontName = L"Yu Gothic UI";
	inline constexpr int fontPx = 48;

	inline constexpr float titleScale = 1.5f;
	inline constexpr float headingScale = 1.f;
	inline constexpr float bodyScale = 0.6f;
	inline constexpr float smallScale = 0.45f;

	inline constexpr float screenWidth = static_cast<float>(WIN_WIDTH);
	inline constexpr float screenHeight = static_cast<float>(WIN_HEIGHT);

	// palette
	inline constexpr DirectX::XMFLOAT4 beige{0.74f, 0.69f, 0.64f, 1.f}; // = HUD hp fill
	inline constexpr DirectX::XMFLOAT4 paper{0.85f, 0.82f, 0.73f, 1.f}; // light panels / banner band
	inline constexpr DirectX::XMFLOAT4 ink{0.31f, 0.294f, 0.212f, 1.f}; // = HUD frame, dark text on beige
	inline constexpr DirectX::XMFLOAT4 night{0.07f, 0.066f, 0.055f, 1.f}; // loading screen background
	inline constexpr DirectX::XMFLOAT4 slate{0.17f, 0.165f, 0.155f, 1.f}; // menu screens (title / result)
	inline constexpr DirectX::XMFLOAT4 decoLine{0.85f, 0.82f, 0.73f, 0.07f}; // backdrop diagonals
	inline constexpr DirectX::XMFLOAT4 dimText{ 0.74f, 0.69f, 0.64f, 0.45f }; // hints, unselected extras
}
