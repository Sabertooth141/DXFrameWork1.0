#include "UIRenderer.h"

UIRenderer::UIRenderer(Renderer& renderer) : context(renderer.GetContext())
{
	ID3D11Device* device = renderer.GetDevice().Get();

	spriteBatch = std::make_unique<DirectX::SpriteBatch>(context.Get());
	states = std::make_unique<DirectX::CommonStates>(device);

	constexpr uint32_t whitePixel = 0xFFFFFFFF;

	D3D11_TEXTURE2D_DESC td = {};
	td.Width = 1;
	td.Height = 1;
	td.MipLevels = 1;
	td.ArraySize = 1;
	td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	td.SampleDesc.Count = 1;
	td.Usage = D3D11_USAGE_IMMUTABLE;
	td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA sd = {};
	sd.pSysMem = &whitePixel;
	sd.SysMemPitch = sizeof(whitePixel);

	Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
	device->CreateTexture2D(&td, &sd, &texture);
	device->CreateShaderResourceView(texture.Get(), nullptr, &whiteTexture);
}

UIRenderer::~UIRenderer() = default;

void UIRenderer::Begin()
{
	assert(!isDrawing && "UiRenderer::Begin called twice without End");
	isDrawing = true;

	spriteBatch->Begin(DirectX::SpriteSortMode_Deferred,
	                   states->NonPremultiplied(), states->LinearClamp(),
	                   states->DepthNone(), states->CullNone());
}

void UIRenderer::DrawRect(DirectX::XMFLOAT2 posPx, DirectX::XMFLOAT2 sizePx, DirectX::XMFLOAT4 color)
{
	assert(isDrawing && "UiRenderer::DrawRect outside Begin / End");

	if (sizePx.x <= 0.f || sizePx.y <= 0.f)
	{
		return;
	}

	// the texture = 1x1, scale = size in pixels, origin (0,0) = posPx = top left
	spriteBatch->Draw(whiteTexture.Get(), posPx, nullptr, DirectX::XMLoadFloat4(&color),
	                  0.f, DirectX::XMFLOAT2(0.f, 0.f), sizePx);
}

void UIRenderer::End()
{
	assert(isDrawing && "UiRenderer::End without Begin");
	isDrawing = false;

	Microsoft::WRL::ComPtr<ID3D11BlendState> prevBlend;
	float prevBlendFactor[4] = {};
	UINT prevSampleMask = 0;
	context->OMGetBlendState(&prevBlend, prevBlendFactor, &prevSampleMask);

	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> prevDepth;
	UINT prevStencilRef = 0;
	context->OMGetDepthStencilState(&prevDepth, &prevStencilRef);

	Microsoft::WRL::ComPtr<ID3D11RasterizerState> prevRaster;
	context->RSGetState(&prevRaster);

	spriteBatch->End();

	context->OMSetBlendState(prevBlend.Get(), prevBlendFactor, prevSampleMask);
	context->OMSetDepthStencilState(prevDepth.Get(), prevStencilRef);
	context->RSSetState(prevRaster.Get());
}
