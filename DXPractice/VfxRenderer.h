#pragma once
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <wrl/client.h>

#include "ConstantBuffer.h"
#include "VfxAtlas.h"

class Camera3D;
class InputLayout;
class PixelShader;
class VertexShader;
class Renderer;

struct VFXVertex
{
	DirectX::XMFLOAT3 pos; // world pos
	DirectX::XMFLOAT4 color;
	DirectX::XMFLOAT2 uv; // -1 ... 1 accross soft shape, (0, 0) = solid
	DirectX::XMFLOAT4 params; // x seed 0..1, y age01, z erosion (0 = none), w floor fade height (0 = off)
	DirectX::XMFLOAT4 style{vfxShadeSoft, 0.f, 0.f, 0.f}; // x shade mode, y blade scanline phase (0..1). Left out = soft
};

static_assert(sizeof(VFXVertex) == 68, "VfxVertex: must match the input layout in VfxRenderer.cpp");

class VfxRenderer
{
public:
	explicit VfxRenderer(Renderer& renderer);
	~VfxRenderer();

	VfxRenderer(const VfxRenderer&) = delete;
	VfxRenderer& operator=(const VfxRenderer&) = delete;

	void Begin(const Camera3D& cam);

	const DirectX::XMFLOAT3& GetCamPos() const
	{
		return camPos;
	}

	const DirectX::XMFLOAT3& GetCamForward() const
	{
		return camForward;
	}

	void DrawCapsule(DirectX::XMFLOAT3 centerA, DirectX::XMFLOAT3 centerB, float radius, DirectX::XMFLOAT4 color);

	void DrawGroundQuad(DirectX::XMFLOAT3 center, float yaw, float halfWidth, float halfLength, DirectX::XMFLOAT4 color);
	// starts at start and runs length along yaw
	void DrawGroundLine(DirectX::XMFLOAT3 start, float yaw, float length, float width, DirectX::XMFLOAT4 color);
	// pie slice with its tip at apex, centered on yaw, halfAngleRad to each side
	void DrawGroundFan(DirectX::XMFLOAT3 apex, float yaw, float radius, float halfAngleRad, DirectX::XMFLOAT4 color, int segments = 24);
	void DrawGroundDisc(DirectX::XMFLOAT3 center, float radius, DirectX::XMFLOAT4 color, int segments = 32);

	// camera facing quad from tail to head. uv x along (-1 tail .. +1 head), y across: soft = tapered needle,
	// with an atlas cell = that cell stretched over the quad (cell x along, cell y across)
	void DrawStreak(DirectX::XMFLOAT3 tail, DirectX::XMFLOAT3 head, float width, DirectX::XMFLOAT4 color,
		DirectX::XMFLOAT4 params = { 0.f, 0.f, 0.f, 0.f }, int atlasCell = vfxNoAtlasCell,
		VfxAtlasId atlas = VfxAtlasId::FLAME);

	// soft round blob or one atlas cell, rotated in the screen plane by rotationRad (turns its pattern with it)
	void DrawBillboard(DirectX::XMFLOAT3 center, float halfSize, DirectX::XMFLOAT4 color, float rotationRad = 0.f,
		DirectX::XMFLOAT4 params = { 0.f, 0.f, 0.f, 0.f }, int atlasCell = vfxNoAtlasCell,
		VfxAtlasId atlas = VfxAtlasId::FLAME);

	// vfx drawn in quad
	void AddVertexQuad(const VFXVertex& v0, const VFXVertex& v1, const VFXVertex& v2, const VFXVertex& v3);

	void Flush(Renderer& renderer, DirectX::FXMMATRIX view);

private:
	// solid uv = 0
	void AddTriangle(const DirectX::XMFLOAT3& p0, const DirectX::XMFLOAT3& p1, const DirectX::XMFLOAT3& p2, const DirectX::XMFLOAT4& color);
	void AddQuad(const DirectX::XMFLOAT3& p0, const DirectX::XMFLOAT3& p1, const DirectX::XMFLOAT3& p2, const DirectX::XMFLOAT3& p3, const DirectX::XMFLOAT4& color);

	void EnsureCapacity(Renderer& renderer, size_t vertexCount);

private:
	std::vector<VFXVertex> vertices;

	// camera
	DirectX::XMFLOAT3 camPos{};
	DirectX::XMFLOAT3 camForward{0.f, 0.f, 1.f};
	DirectX::XMFLOAT3 camRight{1.f, 0.f, 0.f};
	DirectX::XMFLOAT3 camUp{0.f, 1.f, 0.f};

	std::unique_ptr<VertexShader> vertexShader;
	std::unique_ptr<PixelShader> pixelShader;
	std::unique_ptr<InputLayout> inputLayout;

	Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
	Microsoft::WRL::ComPtr<ID3D11Buffer> transformCBuffer;
	size_t vertexBufferCapacity = 0;

	// own states: Renderer stays untouched
	Microsoft::WRL::ComPtr<ID3D11BlendState> blendPremultiplied;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthTestNoWrite;
	Microsoft::WRL::ComPtr<ID3D11RasterizerState> cullNone;

	std::array<ID3D11ShaderResourceView*, vfxAtlasCount> atlasTextures{};
	Microsoft::WRL::ComPtr<ID3D11SamplerState> atlasSampler;

	static constexpr int capsuleSegments = 12;
	static constexpr int capsuleCapRings = 4;
	static constexpr size_t initialVertexReserve = 16384; // 2048 quads
};
