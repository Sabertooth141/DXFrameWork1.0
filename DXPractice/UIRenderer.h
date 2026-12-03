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

	// straight line of any angle, thicknessPx wide, centred on from -> to
	void DrawLine(DirectX::XMFLOAT2 from, DirectX::XMFLOAT2 to, float thicknessPx, DirectX::XMFLOAT4 color);

	// image at its native pixel size (author ui images for 1920x1080 and they stay sharp)
	void DrawImage(ID3D11ShaderResourceView* image, DirectX::XMFLOAT2 posPx,
		DirectX::XMFLOAT4 color = { 1.f, 1.f, 1.f, 1.f });

	// image stretched into sizePx; sourceRect picks a part of the texture in pixels (nullptr = whole)
	void DrawImage(ID3D11ShaderResourceView* image, DirectX::XMFLOAT2 posPx, DirectX::XMFLOAT2 sizePx,
		DirectX::XMFLOAT4 color, const RECT* sourceRect = nullptr);

	static DirectX::XMFLOAT2 GetImageSize(ID3D11ShaderResourceView* image);

	void End();

private:
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;

	std::unique_ptr<DirectX::SpriteBatch> spriteBatch;
	std::unique_ptr<DirectX::CommonStates> states;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> whiteTexture;

	bool isDrawing = false;
};

