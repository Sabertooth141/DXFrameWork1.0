#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// shade modes: how the VFX pixel shader colours a triangle (VFXVertex::style.x, sent as float, rounded in the shader).
// same values as the shade* constants in VFXPixelShader.hlsl
constexpr float vfxShadeSoft = 0.f; // soft blob / needle from uv (particles, streaks, trails)
constexpr float vfxShadeBlade = 1.f; // energy blade: core / body / rim across, scanlines along
constexpr float vfxShadeFlameAtlas = 2.f; // shape from one flame-atlas cell (style.y = cell), tinted by the colour
constexpr float vfxShadeSlashAtlas = 3.f; // shape from one slash-atlas cell, tinted by the colour
constexpr float vfxShadeDustAtlas = 4.f; // dust atlas: tinted for now, lit + fogged from H3

// the VFX texture sheets, bound t0 / t1 / t2 in this order (VfxRenderer::Flush, VFXPixelShader.hlsl)
enum class VfxAtlasId : uint8_t
{
	FLAME = 0,
	SLASH = 1,
	DUST = 2,
};

constexpr int vfxAtlasCount = 3;
constexpr int vfxNoAtlasCell = -1; // procedural soft shape, no atlas

struct VfxAtlasInfo
{
	const char* name; // = the VfxAtlasId enumerator name (VFX panel, Copy as C++)
	const wchar_t* path; // working dir = the exe's: same ../../assets root as the model textures
	int columns;
	int rows;
	float shadeMode; // vfxShade*: picks the texture and its shading
};

// grids must match flameGrid / slashGrid / dustGrid in VFXPixelShader.hlsl.
// sheets are square: a cell is rows / columns times as wide as it is tall
inline constexpr std::array<VfxAtlasInfo, vfxAtlasCount> vfxAtlases{ {
	{ "FLAME", L"../../assets/textures/vfx/flame_puffs_4x4.png", 4, 4, vfxShadeFlameAtlas },
	{ "SLASH", L"../../assets/textures/vfx/slash_variants_2x8.png", 2, 8, vfxShadeSlashAtlas },
	{ "DUST", L"../../assets/textures/vfx/dust_puffs_4x4.png", 4, 4, vfxShadeDustAtlas },
} };

constexpr const VfxAtlasInfo& GetVfxAtlas(VfxAtlasId id)
{
	return vfxAtlases[static_cast<size_t>(id)];
}

constexpr int VfxAtlasCellCount(VfxAtlasId id)
{
	return GetVfxAtlas(id).columns * GetVfxAtlas(id).rows;
}

// width / height of one cell (square sheet)
constexpr float VfxAtlasCellAspect(VfxAtlasId id)
{
	return static_cast<float>(GetVfxAtlas(id).rows) / static_cast<float>(GetVfxAtlas(id).columns);
}