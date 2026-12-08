#pragma once
#include <DirectXMath.h>
#include <random>
#include <string>
#include <vector>

#include "MonoBehavior.h"

class HitVolumeComponent;
class SkeletalAnimatorComponent;
class VfxRenderer;

// flat laser blade along a hit shape's axis (a -> b). Visual only: the hit shape stays owned by HitVolumeComponent
struct EnergyBladeDesc
{
	std::string name; // marker param: BladeOn <name> / BladeOff <name>
	std::string shapeName; // hit shape whose a / b the blade spans, looked up every frame (editor edits follow)
	DirectX::XMFLOAT4 color{1.f, 0.18f, 0.12f, 0.9f};
	int sections = 28;
	float growSec = 0.15f;
	float shrinkSec = 0.15f;
	float floorFadeHeight = 0.3f; // m above y = 0 over which the blade fades out (0 = off)
	float edgeSide = 1.f; // +1 = edge on the bone's +Y side, -1 = -Y
	std::vector<std::string> mirroredClips; // clips that swing the other way: edge side flipped
};

struct EnergyBlade
{
	EnergyBladeDesc desc;
	bool isOn = false;
	std::string clip; // clip that lit it (stop rules)
	float extend0Or1 = 0.f; // linear 0 = gone .. 1 = full; the drawn length eases from it
	float currEdgeSide = 1.f;

	// look: animator-local, restarts each time the blade comes out from nothing
	float bladeTime = 0.f; // s since visible: flicker, scanline scroll
	float intensity = 1.f; // hologram x ignite flicker, goes into color.a

	// glitch: one band of sections shoved sideways for one window
	float glitchTimer = 0.f; // s until the next roll
	int glitchFirst = 0; // first shifted section
	int glitchCount = 0; // 0 = no glitch this window
	float glitchOffset = 0.f; // m along lateralDir

	// rebuilt every LateUpdate while visible, desc.sections + 1 rows
	std::vector<DirectX::XMFLOAT3> edgePoints;
	std::vector<DirectX::XMFLOAT3> spinePoints;
	float tipU = 0.f; // eased length this frame (uv.x of the last row)
	DirectX::XMFLOAT3 lateralDir{}; // unit, towards the edge side this frame
	bool hasLoggedMissingShape = false;
};

class EnergyBladeVfxComponent : public MonoBehavior
{
public:
	void AddBlade(const EnergyBladeDesc& desc);

	void Start() override;
	void LateUpdate(float deltaTime) override;

	void DrawVFX(VfxRenderer& vfxRenderer) const;

private:
	void HandleMarkers();
	EnergyBlade* FindBlade(const std::string& name);
	void TurnOn(EnergyBlade& blade, const std::string& clipName);
	void TurnOff(EnergyBlade& blade, const char* reason);
	void UpdateGlitch(EnergyBlade& blade, float deltaTime);
	void BuildStrip(EnergyBlade& blade);
	void DrawBlade(VfxRenderer& vfxRenderer, const EnergyBlade& blade) const;
	float RandomRange(float minVal, float maxVal);

private:
	SkeletalAnimatorComponent* animator = nullptr;
	const HitVolumeComponent* hitVolume = nullptr;
	std::vector<EnergyBlade> blades;

	std::mt19937 rng{std::random_device{}()};
};
