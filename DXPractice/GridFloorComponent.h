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

	DirectX::XMFLOAT3 fogColor = {0.04f, 0.05f, 0.07f};
	float fogStart = 25.f;
	float fogEnd = 70.f;
};

