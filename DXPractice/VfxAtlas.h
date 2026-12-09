#pragma once

// flame atlas: a square grid of cells in one texture, shared by VfxRenderer and the particles.
// atlasCellsAcross in VFXPixelShader.hlsl must match vfxAtlasCellsAcross
constexpr int vfxAtlasCellsAcross = 4;
constexpr int vfxAtlasCellCount = vfxAtlasCellsAcross * vfxAtlasCellsAcross;
constexpr int vfxNoAtlasCell = -1; // procedural round blob, no atlas