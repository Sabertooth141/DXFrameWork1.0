#pragma once
#include <DirectXMath.h>

class HealthComponent;
class UIRenderer;
class Scene;

class HUDSystem
{
public:
	void Update(const Scene& scene, float deltaTime);
	void Draw(const Scene& scene, UIRenderer& ui) const;

	// edit mode: forget the animated values so the bar shows live hp and resyncs when play starts
	void Reset();

private:
	// what the bar remembers between frames
	struct HpBarState
	{
		bool isSynced = false;
		float lastHp = 0.f;
		float displayedHp = 0.f; // fill =  drops instantly, rise at fillRisePerSec
		float chipHp = 0.f;      // right edge of the chip segment
		float chipDelayLeft = 0.f;
		float flashLeft = 0.f;
	};

	static const HealthComponent* FindPlayerHealth(const Scene& scene);
	static void UpdateHpBar(HpBarState& state, const HealthComponent& health, float deltaTime);
	void DrawPlayerHpBar(UIRenderer& ui, const HealthComponent& health) const;

private:
	HpBarState playerBar;

	static constexpr DirectX::XMFLOAT2 hpBarPos{ 40.f, 40.f };
	static constexpr DirectX::XMFLOAT2 hpBarSize{ 400.f, 12.f };
	static constexpr float hpFrameThickness = 1.f;

	static constexpr DirectX::XMFLOAT4 hpFillColor{ 0.74f, 0.69f, 0.64f, 1.f };
	static constexpr DirectX::XMFLOAT4 hpRefillColor{ 1.f, 1.f, 1.f, 1.f }; // whole fill while it refills
	static constexpr DirectX::XMFLOAT4 hpChipColor{ 0.67f, 0.122f, 0.035f, 1.f };
	static constexpr DirectX::XMFLOAT4 hpFlashColor{ 1.f, 1.f, 1.f, 1.f };
	static constexpr DirectX::XMFLOAT4 hpBackColor{ 0.31f, 0.294f, 0.212f, 0.6f };
	static constexpr DirectX::XMFLOAT4 hpFrameColor{ 0.31f, 0.294f, 0.212f, 1.f };

	static constexpr float chipDelaySec = 0.5f;    // restarts on every hit
	static constexpr float chipDrainPerSec = 0.5f; // fraction of the bar per second
	static constexpr float fillRisePerSec = 0.5f;  // fraction of the bar per second, healing / recovery
	static constexpr float flashSec = 0.12f;       // chip starts white and fades to chip color
};