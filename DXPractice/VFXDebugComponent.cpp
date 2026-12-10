#include "VfxDebugComponent.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "Camera3D.h"
#include "FlamePresets.h"
#include "GameContext.h"
#include "GameObject.h"
#include "ParticleSystem.h"
#include "TextRenderer.h"
#include "VfxAtlas.h"

#ifndef NDEBUG
#include <imgui.h>

namespace
{
	constexpr ImGuiSliderFlags clampFlags = ImGuiSliderFlags_AlwaysClamp;

	// hasChildren: this layer spawns children (body -> flameEmbers), show those sliders
	void LayerSliders(const char* label, ParticleLayerDesc& layer, bool hasChildren = false)
	{
		if (!ImGui::CollapsingHeader(label))
		{
			return;
		}

		ImGui::PushID(label);

		bool isStreak = layer.shape == ParticleShape::STREAK;
		if (ImGui::Checkbox("streak (off = soft quad)", &isStreak))
		{
			layer.shape = isStreak ? ParticleShape::STREAK : ParticleShape::DISC;
		}

		ImGui::SliderFloat("rate", &layer.ratePerSec, 0.f, 400.f, "%.0f /s", clampFlags);
		ImGui::DragFloatRange2("speed scale", &layer.speedScaleMin, &layer.speedScaleMax, 0.01f, 0.f, 2.f, "%.2f", nullptr, clampFlags);
		ImGui::SliderFloat("side jitter", &layer.sideJitter, 0.f, 10.f, "%.2f m/s", clampFlags);
		ImGui::SliderFloat("spawn radius", &layer.spawnRadius, 0.f, 2.f, "%.2f m", clampFlags);
		ImGui::DragFloatRange2("life", &layer.lifeMinSec, &layer.lifeMaxSec, 0.005f, 0.01f, 3.f, "%.2f s", nullptr, clampFlags);

		ImGui::SliderFloat("size start", &layer.sizeStart, 0.005f, 5.f, "%.3f m", clampFlags | ImGuiSliderFlags_Logarithmic);
		ImGui::SliderFloat("size end", &layer.sizeEnd, 0.005f, 5.f, "%.3f m", clampFlags | ImGuiSliderFlags_Logarithmic);
		if (isStreak)
		{
			ImGui::SliderFloat("streak length", &layer.streakLengthSec, 0.f, 0.2f, "%.3f s", clampFlags);
		}

		ImGui::SliderFloat("drag", &layer.drag, 0.f, 10.f, "%.2f /s", clampFlags);
		ImGui::SliderFloat("gravity", &layer.gravity, -10.f, 20.f, "%.2f m/s2", clampFlags);
		if (!isStreak)
		{
			ImGui::SliderFloat("spin max", &layer.rotationSpeedMaxDeg, 0.f, 720.f, "%.0f deg/s", clampFlags);
		}

		// off = procedural soft shape; else every particle picks a random cell of that sheet from the range
		const bool hasAtlas = layer.atlasCellMin != vfxNoAtlasCell;
		const int selectedAtlas = hasAtlas ? static_cast<int>(layer.atlas) : -1;
		if (ImGui::BeginCombo("atlas", hasAtlas ? GetVfxAtlas(layer.atlas).name : "off"))
		{
			if (ImGui::Selectable("off", !hasAtlas))
			{
				layer.atlasCellMin = vfxNoAtlasCell;
				layer.atlasCellMax = vfxNoAtlasCell;
			}
			for (int i = 0; i < vfxAtlasCount; i++)
			{
				// a different sheet: whole sheet as the range (the old cell numbers mean nothing there)
				if (ImGui::Selectable(vfxAtlases[i].name, i == selectedAtlas) && i != selectedAtlas)
				{
					layer.atlas = static_cast<VfxAtlasId>(i);
					layer.atlasCellMin = 0;
					layer.atlasCellMax = VfxAtlasCellCount(layer.atlas) - 1;
				}
			}
			ImGui::EndCombo();
		}
		if (layer.atlasCellMin != vfxNoAtlasCell)
		{
			ImGui::DragIntRange2("atlas cells", &layer.atlasCellMin, &layer.atlasCellMax, 0.1f, 0,
				VfxAtlasCellCount(layer.atlas) - 1, "%d", nullptr, clampFlags);
		}

		ImGui::SliderFloat("turbulence", &layer.turbulenceStrength, 0.f, 60.f, "%.1f m/s2", clampFlags);
		if (layer.turbulenceStrength > 0.f)
		{
			ImGui::SliderFloat("swirl size", &layer.turbulenceScale, 0.1f, 5.f, "%.2f m", clampFlags | ImGuiSliderFlags_Logarithmic);
		}

		if (hasChildren)
		{
			ImGui::SliderFloat("child rate", &layer.childRatePerSec, 0.f, 20.f, "%.1f /s each", clampFlags);
			if (layer.childRatePerSec > 0.f)
			{
				ImGui::SliderFloat("child inherit vel", &layer.childInheritVelocity, 0.f, 1.5f, "%.2f", clampFlags);
				ImGui::SliderFloat("child until age", &layer.childUntilAge01, 0.f, 1.f, "%.2f", clampFlags);
				ImGui::SliderFloat("child spawn size", &layer.childSpawnScale, 0.f, 1.5f, "%.2f", clampFlags);
			}
		}

		ImGui::ColorEdit4("colour start", &layer.colorStart.x);
		ImGui::ColorEdit4("colour mid", &layer.colorMid.x);
		ImGui::ColorEdit4("colour end", &layer.colorEnd.x);
		ImGui::SliderFloat("mid at", &layer.colorMidT, 0.01f, 0.99f, "%.2f", clampFlags);

		ImGui::SliderFloat("erosion", &layer.erosion, 0.f, 1.f, "%.2f", clampFlags);
		ImGui::SliderFloat("floor fade", &layer.floorFadeHeight, 0.f, 2.f, "%.2f m", clampFlags);
		ImGui::Checkbox("floor collide", &layer.isFloorColliding);
		if (layer.isFloorColliding)
		{
			ImGui::SliderFloat("floor spread", &layer.floorSpread, 0.f, 2.f, "%.2f", clampFlags);
		}

		ImGui::PopID();
	}

	// "24" is not a float literal: whole numbers get "24.f", others "9.5f" / "1e-05f"
	void AppendFloat(std::string& out, float value)
	{
		char buffer[32];
		snprintf(buffer, sizeof(buffer), "%g", value);
		out += buffer;
		if (!strpbrk(buffer, ".eE"))
		{
			out += ".";
		}
		out += "f";
	}

	void AppendField(std::string& out, const char* indent, const char* name, float value)
	{
		out += indent;
		out += ".";
		out += name;
		out += " = ";
		AppendFloat(out, value);
		out += ",\n";
	}

	void AppendField(std::string& out, const char* indent, const char* name, const DirectX::XMFLOAT4& value)
	{
		out += indent;
		out += ".";
		out += name;
		out += " = {";
		AppendFloat(out, value.x);
		out += ", ";
		AppendFloat(out, value.y);
		out += ", ";
		AppendFloat(out, value.z);
		out += ", ";
		AppendFloat(out, value.w);
		out += "},\n";
	}

	void AppendField(std::string& out, const char* indent, const char* name, bool value)
	{
		out += indent;
		out += ".";
		out += name;
		out += value ? " = true,\n" : " = false,\n";
	}

	// atlas cells get their own name: an int would be ambiguous between the float and bool AppendField overloads.
	// vfxNoAtlasCell is written by name so the pasted preset reads as "off", not a magic -1
	void AppendCellField(std::string& out, const char* indent, const char* name, int value)
	{
		out += indent;
		out += ".";
		out += name;
		out += " = ";
		out += value == vfxNoAtlasCell ? "vfxNoAtlasCell" : std::to_string(value);
		out += ",\n";
	}

	// same field order as ParticleLayerDesc (designated initializers must follow declaration order)
	void AppendLayer(std::string& out, const char* name, const ParticleLayerDesc& layer)
	{
		auto indent = "\t\t\t\t\t";

		out += "\t\t\t\t.";
		out += name;
		out += " = {\n";

		out += indent;
		out += layer.shape == ParticleShape::STREAK ? ".shape = ParticleShape::STREAK,\n" : ".shape = ParticleShape::DISC,\n";
		AppendField(out, indent, "ratePerSec", layer.ratePerSec);
		AppendField(out, indent, "speedScaleMin", layer.speedScaleMin);
		AppendField(out, indent, "speedScaleMax", layer.speedScaleMax);
		AppendField(out, indent, "sideJitter", layer.sideJitter);
		AppendField(out, indent, "spawnRadius", layer.spawnRadius);
		AppendField(out, indent, "lifeMinSec", layer.lifeMinSec);
		AppendField(out, indent, "lifeMaxSec", layer.lifeMaxSec);
		AppendField(out, indent, "sizeStart", layer.sizeStart);
		AppendField(out, indent, "sizeEnd", layer.sizeEnd);
		AppendField(out, indent, "streakLengthSec", layer.streakLengthSec);
		AppendField(out, indent, "drag", layer.drag);
		AppendField(out, indent, "gravity", layer.gravity);
		AppendField(out, indent, "rotationSpeedMaxDeg", layer.rotationSpeedMaxDeg);
		AppendField(out, indent, "colorStart", layer.colorStart);
		AppendField(out, indent, "colorMid", layer.colorMid);
		AppendField(out, indent, "colorEnd", layer.colorEnd);
		AppendField(out, indent, "colorMidT", layer.colorMidT);
		AppendField(out, indent, "erosion", layer.erosion);
		AppendField(out, indent, "floorFadeHeight", layer.floorFadeHeight);
		AppendField(out, indent, "floorSpread", layer.floorSpread);
		AppendField(out, indent, "isFloorColliding", layer.isFloorColliding);

		out += indent;
		out += ".atlas = VfxAtlasId::";
		out += GetVfxAtlas(layer.atlas).name;
		out += ",\n";

		AppendCellField(out, indent, "atlasCellMin", layer.atlasCellMin);
		AppendCellField(out, indent, "atlasCellMax", layer.atlasCellMax);
		AppendField(out, indent, "turbulenceStrength", layer.turbulenceStrength);
		AppendField(out, indent, "turbulenceScale", layer.turbulenceScale);
		AppendField(out, indent, "childRatePerSec", layer.childRatePerSec);
		AppendField(out, indent, "childInheritVelocity", layer.childInheritVelocity);
		AppendField(out, indent, "childUntilAge01", layer.childUntilAge01);
		AppendField(out, indent, "childSpawnScale", layer.childSpawnScale);

		out += "\t\t\t\t},\n";
	}
}
#endif

void VfxDebugComponent::Start()
{
	MonoBehavior::Start();

	particleSystem = &owner->GetContext().particleSys;
	assert(!FlamePresets().empty() && "FlamePresets.cpp: at least one preset");
}

void VfxDebugComponent::LateUpdate(float deltaTime)
{
	MonoBehavior::LateUpdate(deltaTime);

	const bool isEmitting = isTestLooping || testTimeLeftSec > 0.f;
	if (!isEmitting || !particleSystem)
	{
		ResetTestEmitter();
		return;
	}

	testTimeLeftSec -= deltaTime;
	testElapsedSec += deltaTime;
	EmitTestBreath(deltaTime);
}

void VfxDebugComponent::EmitTestBreath(float deltaTime)
{
	using namespace DirectX;

	const FlamePreset& preset = FlamePresets()[selectedPreset];
	const Camera3D& cam = owner->GetContext().cam3D;

	// flat camera axes: looking down must not tilt the test jet, only testPitchDeg does
	const XMVECTOR flatForward = XMVector3Normalize(XMVectorSetY(cam.GetCamForward(), 0.f));
	const XMVECTOR flatRight = XMVector3Normalize(XMVectorSetY(cam.GetCamRight(), 0.f));

	XMVECTOR emitPos = XMLoadFloat3(&cam.pos) + flatForward * testDistance - flatRight * testSpanHalf;
	emitPos = XMVectorSetY(emitPos, testHeight);

	// aim to the view's right, swung by the sweep (sine), then tipped down by the pitch
	const float sweep = XMConvertToRadians(testSweepDeg) * sinf(XM_2PI * testSweepHz * testElapsedSec);
	const float pitch = XMConvertToRadians(testPitchDeg);
	const XMVECTOR flatAim = flatRight * cosf(sweep) + flatForward * sinf(sweep);
	const XMVECTOR aim = flatAim * cosf(pitch) - XMVectorSet(0.f, 1.f, 0.f, 0.f) * sinf(pitch);

	XMFLOAT3 toPos, dir;
	XMStoreFloat3(&toPos, emitPos);
	XMStoreFloat3(&dir, aim);
	const XMFLOAT3 fromPos = hasLastEmitPos ? lastEmitPos : toPos;

	particleSystem->EmitLayerAlongPath(preset.core, coreCarry, fromPos, toPos, dir, preset.speed, deltaTime);
	// same wiring as FlameStream: body puffs throw off flameEmbers
	particleSystem->EmitLayerAlongPath(preset.body, bodyCarry, fromPos, toPos, dir, preset.speed, deltaTime,
	                                   &preset.flameEmbers);
	particleSystem->EmitLayerAlongPath(preset.embers, emberCarry, fromPos, toPos, dir, preset.speed, deltaTime);

	lastEmitPos = toPos;
	hasLastEmitPos = true;
}

void VfxDebugComponent::ResetTestEmitter()
{
	hasLastEmitPos = false;
	testElapsedSec = 0.f;
	coreCarry = 0.f;
	bodyCarry = 0.f;
	emberCarry = 0.f;
}

#ifndef NDEBUG
void VfxDebugComponent::DrawDebugUI()
{
	ImGui::Begin("VFX");

	GameContext& context = owner->GetContext();
	ImGui::Checkbox("hitbox glow", &context.isDrawingHitboxGlow);

	// every cell of one sheet in front of the camera, laid out like the sheet: checks the cell mapping
	const bool isShowingGrid = context.atlasTestGrid >= 0 && context.atlasTestGrid < vfxAtlasCount;
	if (ImGui::BeginCombo("atlas test grid", isShowingGrid ? vfxAtlases[context.atlasTestGrid].name : "off"))
	{
		if (ImGui::Selectable("off", !isShowingGrid))
		{
			context.atlasTestGrid = -1;
		}
		for (int i = 0; i < vfxAtlasCount; i++)
		{
			if (ImGui::Selectable(vfxAtlases[i].name, i == context.atlasTestGrid))
			{
				context.atlasTestGrid = i;
			}
		}
		ImGui::EndCombo();
	}

	if (particleSystem)
	{
		ImGui::Text("particles %d / %d   overwritten %d", particleSystem->GetLiveCount(), ParticleSystem::maxParticles,
			particleSystem->GetOverwriteCount());
	}

	std::vector<FlamePreset>& presets = FlamePresets();
	selectedPreset = std::clamp(selectedPreset, 0, static_cast<int>(presets.size()) - 1);

	ImGui::SeparatorText("Flame preset");
	if (ImGui::BeginCombo("preset", presets[selectedPreset].name))
	{
		for (int i = 0; i < static_cast<int>(presets.size()); i++)
		{
			if (ImGui::Selectable(presets[i].name, i == selectedPreset))
			{
				selectedPreset = i;
			}
		}
		ImGui::EndCombo();
	}

	FlamePreset& preset = presets[selectedPreset];
	ImGui::SliderFloat("mouth speed", &preset.speed, 0.f, 60.f, "%.1f m/s", clampFlags);

	ImGui::SeparatorText("Hit spine");
	ImGui::SliderFloat("emit interval", &preset.emitIntervalSec, 0.01f, 0.2f, "%.3f s", clampFlags);
	ImGui::SliderFloat("sphere life", &preset.sphereLifeSec, 0.1f, 3.f, "%.2f s", clampFlags);
	ImGui::SliderFloat("radius start", &preset.sphereStartRadius, 0.05f, 3.f, "%.2f m", clampFlags);
	ImGui::SliderFloat("radius end", &preset.sphereEndRadius, 0.05f, 5.f, "%.2f m", clampFlags);
	ImGui::SliderFloat("hit scale", &preset.hitRadiusScale, 0.3f, 1.f, "%.2f", clampFlags);
	ImGui::SliderFloat("max link", &preset.maxLinkLength, 0.5f, 10.f, "%.1f m", clampFlags);
	ImGui::SliderFloat("aim pitch", &preset.aimPitchDeg, -30.f, 90.f, "%.0f deg", clampFlags);

	if (ImGui::Button("Copy as C++"))
	{
		CopyPresetAsCpp();
	}

	ImGui::SeparatorText("Test breath");
	if (ImGui::Button("Breath"))
	{
		testTimeLeftSec = testBreathSec;
	}
	ImGui::SameLine();
	ImGui::Checkbox("loop", &isTestLooping);
	ImGui::SliderFloat("duration", &testBreathSec, 0.1f, 3.f, "%.2f s", clampFlags);
	ImGui::SliderFloat("distance", &testDistance, 2.f, 40.f, "%.1f m", clampFlags);
	ImGui::SliderFloat("height", &testHeight, 0.f, 15.f, "%.1f m", clampFlags);
	ImGui::SliderFloat("start left", &testSpanHalf, 0.f, 20.f, "%.1f m", clampFlags);
	ImGui::SliderFloat("pitch down", &testPitchDeg, -30.f, 90.f, "%.0f deg", clampFlags);
	ImGui::SliderFloat("sweep", &testSweepDeg, 0.f, 90.f, "%.0f deg", clampFlags);
	ImGui::SliderFloat("sweep rate", &testSweepHz, 0.05f, 3.f, "%.2f Hz", clampFlags);

	ImGui::SeparatorText("Layers");
	LayerSliders("core", preset.core);
	LayerSliders("body", preset.body, true);
	LayerSliders("embers", preset.embers);
	LayerSliders("flame embers", preset.flameEmbers);

	ImGui::End();
}

void VfxDebugComponent::CopyPresetAsCpp() const
{
	const FlamePreset& preset = FlamePresets()[selectedPreset];
	auto indent = "\t\t\t\t";

	// one table entry, indented for BuildFlamePresets' return list (declaration order)
	std::string out = "\t\t\t{\n";
	out += indent;
	out += ".name = \"";
	out += preset.name;
	out += "\",\n";
	AppendField(out, indent, "speed", preset.speed);
	AppendField(out, indent, "emitIntervalSec", preset.emitIntervalSec);
	AppendField(out, indent, "sphereLifeSec", preset.sphereLifeSec);
	AppendField(out, indent, "sphereStartRadius", preset.sphereStartRadius);
	AppendField(out, indent, "sphereEndRadius", preset.sphereEndRadius);
	AppendField(out, indent, "hitRadiusScale", preset.hitRadiusScale);
	AppendField(out, indent, "maxLinkLength", preset.maxLinkLength);
	AppendField(out, indent, "aimPitchDeg", preset.aimPitchDeg);
	AppendLayer(out, "core", preset.core);
	AppendLayer(out, "body", preset.body);
	AppendLayer(out, "embers", preset.embers);
	AppendLayer(out, "flameEmbers", preset.flameEmbers);
	out += "\t\t\t},\n";

	ImGui::SetClipboardText(out.c_str());
	textRenderer->Log("[VFX] copied preset '%s' as C++", preset.name);
}
#endif
