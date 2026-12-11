#pragma once
#include <DirectXMath.h>

#include "InputDevice.h"
#include "PixelShader.h"
#include "PlayerController.h"
#include "UIStyle.h"

class Renderer;
class RecoveryComponent;
class TextRenderer;
class HealthComponent;
class UIRenderer;
class Scene;

class HUDSystem
{
public:
	// once at startup: loads the HUD images (missing file = stand-in shape)
	void Init(Renderer& renderer);

	void Update(const Scene& scene, float deltaTime);
	void Draw(const Scene& scene, TextRenderer& textRenderer, UIRenderer& ui, InputDevice& device) const;

	// edit mode: forget the animated values so the bar shows live hp and resyncs when play starts
	void Reset();

private:
	// what the bar remembers between frames
	struct HpBarState
	{
		bool isSynced = false;
		float lastHp = 0.f;
		float displayedHp = 0.f; // fill =  drops instantly, rise at fillRisePerSec
		float chipHp = 0.f; // right edge of the chip segment
		float chipDelayLeft = 0.f;
		float flashLeft = 0.f;
	};

	static const GameObject* FindPlayer(const Scene& scene);
	static void UpdateHpBar(HpBarState& state, const HealthComponent& health, float deltaTime);
	void DrawPlayerHpBar(UIRenderer& ui, const HealthComponent& health) const;
	void DrawRecoverySlot(UIRenderer& ui, TextRenderer& text, const RecoveryComponent& recovery, InputDevice& device) const;

private:
	HpBarState playerBar;
	ID3D11ShaderResourceView* recoveryIcon = nullptr;

	static constexpr DirectX::XMFLOAT2 hpBarPos{40.f, 40.f};
	static constexpr DirectX::XMFLOAT2 hpBarSize{400.f, 12.f};
	static constexpr float hpFrameThickness = 1.f;

	static constexpr DirectX::XMFLOAT4 hpFillColor = UIStyle::HUD;
	static constexpr DirectX::XMFLOAT4 hpRefillColor = UIStyle::flash; // whole fill while it refills
	static constexpr DirectX::XMFLOAT4 hpChipColor = UIStyle::warning;
	static constexpr DirectX::XMFLOAT4 hpFlashColor = UIStyle::flash;
	static constexpr DirectX::XMFLOAT4 hpBackColor = UIStyle::hpBack;
	static constexpr DirectX::XMFLOAT4 hpFrameColor = UIStyle::frame;

	static constexpr float chipDelaySec = 0.5f; // restarts on every hit
	static constexpr float chipDrainPerSec = 0.5f; // fraction of the bar per second
	static constexpr float fillRisePerSec = 0.5f; // fraction of the bar per second, healing / recovery
	static constexpr float flashSec = 0.12f; // chip starts white and fades to chip color

	// recovery slot (1920x1080 logic px): icon, key button below-right of it, charge count right of the icon.
	// placeholder spots under the hp bar: move them where you like
	static constexpr auto recoveryIconPath = L"../../assets/ui/recoveryIcon.png";
	static constexpr DirectX::XMFLOAT2 recoveryIconPos{WIN_WIDTH - 250.f, WIN_HEIGHT - 180.f};
	static constexpr DirectX::XMFLOAT2 recoveryIconSize{64.f, 64.f};
	static constexpr DirectX::XMFLOAT2 recoveryKeyPos{ recoveryIconPos.x + 50.f, recoveryIconPos.y + 50.f}; // top left of the key button
	static constexpr float recoveryKeySize = 34.f;
	static constexpr DirectX::XMFLOAT2 recoveryCountPos{ recoveryIconPos.x + 80, recoveryIconPos.y + 10.f }; // top left of "x3"

	static constexpr DirectX::XMFLOAT4 recoveryDimColor{0.4f, 0.4f, 0.4f, 0.7f}; // icon tint while unusable
	static constexpr DirectX::XMFLOAT4 recoveryCoverColor{0.f, 0.f, 0.f, 0.55f}; // cooldown cover
	static constexpr DirectX::XMFLOAT4 recoveryKeyBackColor = UIStyle::banner;
};
