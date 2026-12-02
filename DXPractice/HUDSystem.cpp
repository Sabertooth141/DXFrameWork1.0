#include "HUDSystem.h"

#include "HealthComponent.h"
#include "Scene.h"
#include "UIRenderer.h"

void HUDSystem::Draw(const Scene& scene, UIRenderer& ui) const
{
	if (const HealthComponent* health = FindPlayerHealth(scene))
	{
		DrawPlayerHpBar(ui, *health);
	}
}

const HealthComponent* HUDSystem::FindPlayerHealth(const Scene& scene)
{
	for (const auto& object : scene.GetObjects())
	{
		if (object->GetTag() != ObjectTag::PLAYER || scene.IsPendingDestroy(object.get()))
		{
			continue;
		}

		return object->GetComponent<HealthComponent>();
	}

	return nullptr;
}

void HUDSystem::DrawPlayerHpBar(UIRenderer& ui, const HealthComponent& health) const
{
	const float x = hpBarPos.x;
	const float y = hpBarPos.y;
	const float w = hpBarSize.x;
	const float h = hpBarSize.y;
	const float t = hpFrameThickness;

	// frame: four edges around the bar
	ui.DrawRect({ x - t, y - t }, { w + t * 2.f, t }, hpFrameColor); // top
	ui.DrawRect({ x - t, y + h }, { w + t * 2.f, t }, hpFrameColor); // bottom
	ui.DrawRect({ x - t, y }, { t, h }, hpFrameColor);               // left
	ui.DrawRect({ x + w, y }, { t, h }, hpFrameColor);               // right

	ui.DrawRect({ x, y }, { w, h }, hpBackColor);

	const float maxHp = health.GetMaxHp();
	const float ratio = maxHp > 0.f ? std::clamp(health.GetCurrHp() / maxHp, 0.f, 1.f) : 0.f;
	ui.DrawRect({ x, y }, { w * ratio, h }, hpFillColor);
}
