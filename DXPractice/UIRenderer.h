#pragma once
#include <DirectXMath.h>
#include <memory>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <CommonStates.h>

#include "ConstantBuffer.h"

class UIRenderer
{
public:
	explicit UIRenderer(Renderer& renderer);
	~UIRenderer();

	UIRenderer(const UIRenderer&) = delete;
	UIRenderer& operator=(const UIRenderer&) = delete;

	void Begin();
	void DrawRect(DirectX::XMFLOAT2 posPx, DirectX::XMFLOAT2 sizePx, DirectX::XMFLOAT4 color);
	void End();

private:
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;

	std::unique_ptr<DirectX::SpriteBatch> spriteBatch;
	std::unique_ptr<DirectX::CommonStates> states;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> whiteTexture;

	bool isDrawing = false;
};

