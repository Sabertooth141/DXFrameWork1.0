#pragma once
#include "MonoBehavior.h"

class HealthComponent;

class RecoveryComponent : public MonoBehavior
{
public:
	void Start() override;
	void Update(float deltaTime) override;

#ifndef NDEBUG
	void DrawDebugUI() override;
#endif

	// false = nothing happened: no charges, cooling down, full hp, dead, or no HealthComponent
	bool TryUse();
	bool CanUse() const;
	void Refill();

	// before Start the charges are not set yet: show a full stock (edit mode HUD)
	int GetCharges() const
	{
		return IsStarted() ? charges : maxCharges;
	}

	// 1 = just used, 0 = ready (HUD cover)
	float GetCooldown0To1() const
	{
		return cooldownSec > 0.f ? cooldownLeft / cooldownSec : 0.f;
	}

public:
	int maxCharges = 3;
	float healRatio = 0.35f; // of max hp per use
	float cooldownSec = 0.6f; // a double-tap must not burn two charges

private:
	HealthComponent* health = nullptr;
	int charges = 0;
	float cooldownLeft = 0.f;
};
