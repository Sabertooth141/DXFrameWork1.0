#include "HUDSystem.h"

#include <filesystem>

#include "HealthComponent.h"
#include "PlayerController.h"
#include "RecoveryComponent.h"
#include "Scene.h"
#include "TextRenderer.h"
#include "TextureCache.h"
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

	void DrawFrame(UIRenderer& ui, DirectX::XMFLOAT2 pos, DirectX::XMFLOAT2 size, float t, DirectX::XMFLOAT4 color)
	{
		ui.DrawRect({pos.x - t, pos.y - t}, {size.x + t * 2.f, t}, color); // top
		ui.DrawRect({pos.x - t, pos.y + size.y}, {size.x + t * 2.f, t}, color); // bottom
		ui.DrawRect({pos.x - t, pos.y}, {t, size.y}, color); // left
		ui.DrawRect({pos.x + size.x, pos.y}, {t, size.y}, color); // right
	}
}

void HUDSystem::Draw(const Scene& scene, TextRenderer& textRenderer, UIRenderer& ui, InputDevice& device) const
{
	const GameObject* player = FindPlayer(scene);
	if (!player)
	{
		return;
	}

	if (const HealthComponent* health = player->GetComponent<HealthComponent>())
	{
		DrawPlayerHpBar(ui, *health);
	}

	if (const RecoveryComponent* recovery = player->GetComponent<RecoveryComponent>())
	{
		DrawRecoverySlot(ui, textRenderer, *recovery, device);
	}
}

void HUDSystem::Init(Renderer& renderer)
{
	if (std::filesystem::exists(recoveryIconPath))
	{
		recoveryIcon = TextureCache::Load(renderer, recoveryIconPath, false);
	}
}

void HUDSystem::DrawRecoverySlot(UIRenderer& ui, TextRenderer& text, const RecoveryComponent& recovery, InputDevice& device) const
{
	const bool canUse = recovery.CanUse();
	const float x = recoveryIconPos.x;
	const float y = recoveryIconPos.y;
	const float w = recoveryIconSize.x;
	const float h = recoveryIconSize.y;

	// icon: white tint = the image as authored, dim = F does nothing right now
	if (recoveryIcon)
	{
		ui.DrawImage(recoveryIcon, recoveryIconPos, recoveryIconSize, canUse ? UIStyle::flash : recoveryDimColor);
	}

	DrawFrame(ui, recoveryIconPos, recoveryIconSize, hpFrameThickness, hpFrameColor);

	// cooldown: dark cover over the icon, shrinking from the top as it gets ready again
	const float cooldown0To1 = recovery.GetCooldown0To1();
	if (cooldown0To1 > 0.f)
	{
		ui.DrawRect(recoveryIconPos, {w, h * cooldown0To1}, recoveryCoverColor);
	}

	// key button: the bound key for the device in use
	const DirectX::XMFLOAT2 keySize{recoveryKeySize, recoveryKeySize};
	ui.DrawRect(recoveryKeyPos, keySize, recoveryKeyBackColor);
	DrawFrame(ui, recoveryKeyPos, keySize, hpFrameThickness, canUse ? UIStyle::HUD : hpFrameColor);

	const char* keyLabel = device == InputDevice::GAMEPAD ? "->" : "F";
	const float keyCenterY = recoveryKeyPos.y + recoveryKeySize * 0.5f;
	text.DrawScreen(keyLabel, {recoveryKeyPos.x + recoveryKeySize * 0.5f, keyCenterY - text.GetCapCenterOffset(UIStyle::smallScale)},
	                canUse ? UIStyle::text : UIStyle::dimText, UIStyle::headingScale, TextAlign::Center);

	// charges left, red when empty
	char countText[16];
	snprintf(countText, sizeof(countText), "x%d", recovery.GetCharges());
	text.DrawScreen(countText, recoveryCountPos, recovery.GetCharges() > 0 ? UIStyle::text : UIStyle::warning,
	                UIStyle::headingScale);
}

void HUDSystem::Update(const Scene& scene, float deltaTime)
{
	const GameObject* player = FindPlayer(scene);
	const HealthComponent* health = player ? player->GetComponent<HealthComponent>() : nullptr;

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

const GameObject* HUDSystem::FindPlayer(const Scene& scene)
{
	for (const auto& object : scene.GetObjects())
	{
		if (object->GetTag() != ObjectTag::PLAYER || scene.IsPendingDestroy(object.get()))
		{
			continue;
		}

		return object.get();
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
	ui.DrawRect({x - t, y - t}, {w + t * 2.f, t}, hpFrameColor); // top
	ui.DrawRect({x - t, y + h}, {w + t * 2.f, t}, hpFrameColor); // bottom
	ui.DrawRect({x - t, y}, {t, h}, hpFrameColor); // left
	ui.DrawRect({x + w, y}, {t, h}, hpFrameColor); // right

	ui.DrawRect({x, y}, {w, h}, hpBackColor);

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
	ui.DrawRect({x + w * ratio, y}, {w * (chipRatio - ratio), h}, LerpColor(hpChipColor, hpFlashColor, flashT));

	// refilling (heal / stand-in recovery): the whole fill goes white until it catches up with live hp
	const bool isRefilling = playerBar.isSynced && playerBar.displayedHp < currHp;
	ui.DrawRect({x, y}, {w * ratio, h}, isRefilling ? hpRefillColor : hpFillColor);
}
