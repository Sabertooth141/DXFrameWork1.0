#pragma once
#include <DirectXMath.h>

class HealthComponent;
class UIRenderer;
class Scene;

class HUDSystem
{
public:
	void Draw(const Scene& scene, UIRenderer& ui) const;

private:
	static const HealthComponent* FindPlayerHealth(const Scene& scene);
	void DrawPlayerHpBar(UIRenderer& ui, const HealthComponent& health) const;

private:
	static constexpr DirectX::XMFLOAT2 hpBarPos{ 40.f, 40.f };
	static constexpr DirectX::XMFLOAT2 hpBarSize{ 400.f, 12.f };
	static constexpr float hpFrameThickness = 1.f;

	static constexpr DirectX::XMFLOAT4 hpFillColor{ 0.91f, 0.898f, 0.87f, 1.f };
	static constexpr DirectX::XMFLOAT4 hpBackColor{ 0.31f, 0.294f, 0.212f, 0.6f };
	static constexpr DirectX::XMFLOAT4 hpFrameColor{ 0.31f, 0.294f, 0.212f, 1.f };
};

