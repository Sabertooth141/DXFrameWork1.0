#include "UIRenderer.h"

#include "WindowSettings.h"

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

	// sprite batch works in backbuffer pixels; ui is laid out in logic pixels (WIN_WIDTH x WIN_HEIGHT),
	// the same space TextRenderer and Window::ClientToLogic use. The backbuffer can be smaller (work-area fit)
	D3D11_VIEWPORT viewport{};
	UINT viewportCount = 1;
	context->RSGetViewports(&viewportCount, &viewport);

	float scaleX = 1.f;
	float scaleY = 1.f;
	if (viewportCount > 0 && viewport.Width > 0.f && viewport.Height > 0.f)
	{
		scaleX = viewport.Width / static_cast<float>(WIN_WIDTH);
		scaleY = viewport.Height / static_cast<float>(WIN_HEIGHT);
	}

	spriteBatch->Begin(DirectX::SpriteSortMode_Deferred,
		states->NonPremultiplied(), states->LinearClamp(),
		states->DepthNone(), states->CullNone(),
		nullptr, DirectX::XMMatrixScaling(scaleX, scaleY, 1.f));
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

void UIRenderer::DrawLine(DirectX::XMFLOAT2 from, DirectX::XMFLOAT2 to, float thicknessPx, DirectX::XMFLOAT4 color)
{
	assert(isDrawing && "UiRenderer::DrawLine outside Begin / End");

	const float dx = to.x - from.x;
	const float dy = to.y - from.y;
	const float length = std::sqrt(dx * dx + dy * dy);
	if (length <= 0.f || thicknessPx <= 0.f)
	{
		return;
	}

	// 1x1 texture -> length x thickness, rotated about its left-middle (texture px (0, 0.5)) which sits on from.
	// y points down, so atan2(dy, dx) turns clockwise towards to
	spriteBatch->Draw(whiteTexture.Get(), from, nullptr, DirectX::XMLoadFloat4(&color),
		std::atan2(dy, dx), DirectX::XMFLOAT2(0.f, 0.5f), DirectX::XMFLOAT2(length, thicknessPx));
}

void UIRenderer::DrawImage(ID3D11ShaderResourceView* image, DirectX::XMFLOAT2 posPx, DirectX::XMFLOAT4 color)
{
	if (!image)
	{
		return;
	}

	DrawImage(image, posPx, GetImageSize(image), color);
}

void UIRenderer::DrawImage(ID3D11ShaderResourceView* image, DirectX::XMFLOAT2 posPx, DirectX::XMFLOAT2 sizePx, DirectX::XMFLOAT4 color, const RECT* sourceRect)
{
	assert(isDrawing && "UiRenderer::DrawImage outside Begin / End");

	// missing file = null srv: skip 
	if (!image || sizePx.x <= 0.f || sizePx.y <= 0.f)
	{
		return;
	}

	// whole pixels: a native size image at a half pixel would be resampled and blur
	const LONG left = static_cast<LONG>(std::lround(posPx.x));
	const LONG top = static_cast<LONG>(std::lround(posPx.y));
	const RECT dest{ left, top, left + static_cast<LONG>(std::lround(sizePx.x)), top + static_cast<LONG>(std::lround(sizePx.y)) };

	spriteBatch->Draw(image, dest, sourceRect, DirectX::XMLoadFloat4(&color));
}

DirectX::XMFLOAT2 UIRenderer::GetImageSize(ID3D11ShaderResourceView* image)
{
	if (!image)
	{
		return { 0.f, 0.f };
	}

	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	image->GetResource(&resource);

	Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
	if (FAILED(resource.As(&texture)))
	{
		return { 0.f, 0.f };
	}

	D3D11_TEXTURE2D_DESC desc{};
	texture->GetDesc(&desc);
	return { static_cast<float>(desc.Width), static_cast<float>(desc.Height) };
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
