#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "MenuInput.h"
#include "Scene.h"

// the simulation report: win / lose title, a few numbers, retry or back to title
class ResultScene : public Scene
{
public:
	using Scene::Scene;

	void OnEnter() override;
	void OnUpdate(float deltaTime) override;
	void OnDrawUI(TextRenderer& text, UIRenderer& ui) override;

private:
	enum class ResultItem : uint8_t
	{
		RETRY,
		TITLE,
		COUNT
	};

	struct ReportRow
	{
		std::string label;
		std::string value;
	};

	void Confirm(ResultItem item);
	void DrawReport(TextRenderer& text) const;

private:
	MenuInputReader menuInput;

	std::string titleText; // already letter-spaced
	std::vector<ReportRow> rows;

	int selectedIndex = 0;
};