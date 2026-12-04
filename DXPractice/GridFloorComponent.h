#pragma once
#include "GridFloorData.h"
#include "MonoBehavior.h"

class GridFloorComponent : public MonoBehavior
{
public:
	void OnAttach(GameContext& context) override;

#ifndef NDEBUG
	void DrawDebugUI() override;
#endif

public:
	GridFloorData data{};

	DirectX::XMFLOAT3 fogColor = { 0.191f, 0.233f, 0.316f };
	float fogStart = 25.f;
	float fogEnd = 70.f;
};

