#include "RecoveryComponent.h"

#include <imgui.h>

#include "GameObject.h"
#include "HealthComponent.h"
#include "TextRenderer.h"

void RecoveryComponent::Start()
{
	MonoBehavior::Start();

	health = owner->GetComponent<HealthComponent>();
	charges = maxCharges;
	cooldownLeft = 0.f;

#ifndef NDEBUG
	if (!health)
	{
		textRenderer->Log("[Recovery] %s: no HealthComponent, recovery does nothing", owner->GetName().c_str());
	}
#endif
}

void RecoveryComponent::Update(float deltaTime)
{
	MonoBehavior::Update(deltaTime);

	cooldownLeft = (std::max)(0.f, cooldownLeft - deltaTime);
}

#ifndef NDEBUG
void RecoveryComponent::DrawDebugUI()
{
	const std::string title = "Recovery##" + owner->GetName();
	ImGui::Begin(title.c_str());

	ImGui::Text("charges  %d / %d", GetCharges(), maxCharges);
	ImGui::Text("cooldown %.2f s", cooldownLeft);
	ImGui::Text("can use  %s", CanUse() ? "yes" : "no");
	if (ImGui::Button("Refill"))
	{
		Refill();
	}

	ImGui::SliderInt("max charges", &maxCharges, 0, 10);
	ImGui::SliderFloat("heal", &healRatio, 0.f, 1.f, "%.2f of max hp");
	ImGui::SliderFloat("cooldown", &cooldownSec, 0.f, 3.f, "%.2f s");

	ImGui::End();
}
#endif

bool RecoveryComponent::TryUse()
{
	if (!CanUse())
	{
		return false;
	}

	const float healed = health->ApplyRecovery(health->GetMaxHp() * healRatio);
	charges -= 1;
	cooldownLeft = cooldownSec;

#ifndef NDEBUG
	textRenderer->Log("[Recovery] %s +%.0f hp (%d left)", owner->GetName().c_str(), healed, charges);
#endif
	return true;
}

bool RecoveryComponent::CanUse() const
{
	return health &&
		!health->IsDead() &&
		GetCharges() > 0 &&
		cooldownLeft <= 0.f &&
		health->GetCurrHp() < health->GetMaxHp();
}

void RecoveryComponent::Refill()
{
	charges = maxCharges;
	cooldownLeft = 0.f;
}
