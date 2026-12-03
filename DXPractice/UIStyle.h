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

	// palette: dark sci-fi blue
	inline constexpr DirectX::XMFLOAT4 backGround{ 0.051f, 0.055f, 0.071f, 1.f}; // loading screen background
	inline constexpr DirectX::XMFLOAT4 menuScreen{ 0.051f, 0.055f, 0.071f, 1.f}; // menu screens (title / result)
	inline constexpr DirectX::XMFLOAT4 HUD{0.161f, 0.714f, 0.965f, 1.f}; //  accent: HP fill, status text
	inline constexpr DirectX::XMFLOAT4 banner{ 0.102f, 0.114f, 0.141f, 1.f}; //  light panels / banner band
	inline constexpr DirectX::XMFLOAT4 frame{ 0.173f, 0.192f, 0.235f, 1.f}; //  HUD frame, dark text on banner
	inline constexpr DirectX::XMFLOAT4 decoLine{0.5333f, 0.9059f, 0.9882f, 0.06f}; // accent @ 6% backdrop diagonals
	inline constexpr DirectX::XMFLOAT4 text{ 0.957f, 0.965f, 0.976f, 1.f}; //  main font color
	inline constexpr DirectX::XMFLOAT4 dimText{ 0.545f, 0.576f, 0.631f, 1.f}; //  hints, unselected extras
	inline constexpr DirectX::XMFLOAT4 warning{ 0.902f, 0.180f, 0.239f, 1.f}; //  low HP / danger / HP chip
	inline constexpr DirectX::XMFLOAT4 flash{1.f, 1.f, 1.f, 1.f}; // white hit flash / refill highlight
	inline constexpr DirectX::XMFLOAT4 hpBack{0.0431f, 0.1333f, 0.2000f, 0.6f}; // frame @ 60%, empty part of bars
}
