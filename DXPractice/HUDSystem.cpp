#include "HUDSystem.h"

#include "HealthComponent.h"
#include "Scene.h"
#include "UIRenderer.h"

namespace
{
	DirectX::XMFLOAT4 LerpColor(const DirectX::XMFLOAT4& from, const DirectX::XMFLOAT4& to, float t)
	{
		return
		{
			from.x + (to.x - from.x) * t,
			from.y + (to.y - from.y) * t,
			from.z + (to.z - from.z) * t,
			from.w + (to.w - from.w) * t
		};
	}
}

void HUDSystem::Draw(const Scene& scene, UIRenderer& ui) const
{
	if (const HealthComponent* health = FindPlayerHealth(scene))
	{
		DrawPlayerHpBar(ui, *health);
	}
}

void HUDSystem::Update(const Scene& scene, float deltaTime)
{
	const HealthComponent* health = FindPlayerHealth(scene);
	if (!health)
	{
		playerBar = {};
		return;
	}

	UpdateHpBar(playerBar, *health, deltaTime);
}

void HUDSystem::Reset()
{
	playerBar = {};
}

void HUDSystem::UpdateHpBar(HpBarState& state, const HealthComponent& health, float deltaTime)
{
	const float currHp = health.GetCurrHp();

	if (!state.isSynced)
	{
		state.isSynced = true;
		state.lastHp = currHp;
		state.displayedHp = currHp;
		state.chipHp = currHp;
		state.chipDelayLeft = 0.f;
		state.flashLeft = 0.f;
		return;
	}

	state.flashLeft = (std::max)(state.flashLeft - deltaTime, 0.f);
	if (state.chipDelayLeft > 0.f)
	{
		state.chipDelayLeft = (std::max)(state.chipDelayLeft - deltaTime, 0.f);
	}
	else
	{
		state.chipHp -= chipDrainPerSec * health.GetMaxHp() * deltaTime;
	}

	if (currHp < state.lastHp)
	{
		const bool wasRefilling = state.displayedHp < state.lastHp;
		state.displayedHp = (std::min)(state.displayedHp, currHp);

		if (wasRefilling)
		{
			// mid-refill: no chip / flash, the bar just drops and keeps refilling white
			state.chipHp = state.displayedHp;
			state.chipDelayLeft = 0.f;
			state.lastHp = currHp;
			return;
		}

		// hit: the chip starts from what the bar showed. A chip already showing keeps its edge,
		// so a combo builds one chip. The fill drops at once so the hit reads immediately
		state.chipHp = (std::max)(state.chipHp, state.lastHp);
		state.chipDelayLeft = chipDelaySec;
		state.flashLeft = flashSec;
	}
	else if (currHp > state.lastHp)
	{
		// heal / stand-in recovery: the loss is undone, so drop the chip and let the fill refill white
		state.chipHp = state.displayedHp;
		state.chipDelayLeft = 0.f;
	}

	if (state.displayedHp < currHp)
	{
		state.displayedHp = (std::min)(state.displayedHp + fillRisePerSec * health.GetMaxHp() * deltaTime, currHp);
	}

	// the chip never sits below the fill. Not currHp: while refilling the fill is below live hp,
	// and clamping to currHp would draw the refill gap as a chip
	state.chipHp = (std::max)(state.chipHp, state.displayedHp);
	state.lastHp = currHp;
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
	if (maxHp <= 0.f)
	{
		return;
	}

	const float currHp = health.GetCurrHp();

	// not synced yet (first frame, edit mode): Update has not run for this player, show the live value
	const float fillHp = playerBar.isSynced ? playerBar.displayedHp : currHp;
	const float chipHp = playerBar.isSynced ? (std::max)(playerBar.chipHp, fillHp) : fillHp;

	const float ratio = std::clamp(fillHp / maxHp, 0.f, 1.f);
	const float chipRatio = std::clamp(chipHp / maxHp, 0.f, 1.f);

	const float flashT = playerBar.flashLeft / flashSec;
	ui.DrawRect({ x + w * ratio, y }, { w * (chipRatio - ratio), h }, LerpColor(hpChipColor, hpFlashColor, flashT));

	// refilling (heal / stand-in recovery): the whole fill goes white until it catches up with live hp
	const bool isRefilling = playerBar.isSynced && playerBar.displayedHp < currHp;
	ui.DrawRect({ x, y }, { w * ratio, h }, isRefilling ? hpRefillColor : hpFillColor);
}
