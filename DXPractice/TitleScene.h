#pragma once
#include <cstdint>
#include <d3d11.h>

#include "MenuInput.h"
#include "Scene.h"

class TitleScene : public Scene
{
public:
	using Scene::Scene;

	void OnEnter() override;
	void OnUpdate(float deltaTime) override;
	void OnDrawUI(TextRenderer& text, UIRenderer& ui) override;

private:
	enum class TitleItem : uint8_t
	{
		START,
		QUIT,
		COUNT
	};

	void Confirm(TitleItem item);
	void DrawLogo(TextRenderer& text, UIRenderer& ui) const;

private:
	MenuInputReader menuInput;

	// owned by TextureCache; null = no file, the title is drawn as text instead
	ID3D11ShaderResourceView* logoImage = nullptr;

	int selectedIndex = 0;
};