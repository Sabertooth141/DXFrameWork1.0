#include "VfxDebugComponent.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

#include "Camera3D.h"
#include "FlamePresets.h"
#include "GameContext.h"
#include "GameObject.h"
#include "HitVfxPresets.h"
#include "ParticleSystem.h"
#include "TextRenderer.h"
#include "VfxAtlas.h"

#ifndef NDEBUG
#include <imgui.h>

namespace
{
	constexpr ImGuiSliderFlags clampFlags = ImGuiSliderFlags_AlwaysClamp;

	// hasChildren: this layer spawns children (body -> flameEmbers), show those sliders
	// childName / child2Name: this layer spawns children (body -> flame embers / flame dust), show those sliders
	void LayerSliders(const char* label, ParticleLayerDesc& layer, const char* childName = nullptr,
	                  const char* child2Name = nullptr)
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
			ImGui::SliderFloat("streak length", &layer.streakLengthSec, 0.f, 0.2f, "%.3f s (from speed)", clampFlags);
			ImGui::SliderFloat("fixed length", &layer.streakLengthM, 0.f, 15.f, "%.2f m (0 = from speed)", clampFlags);
			if (layer.streakLengthM > 0.f)
			{
				ImGui::SliderFloat("grow", &layer.streakGrowSec, 0.f, 0.2f, "%.3f s", clampFlags);
			}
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

		if (childName)
		{
			ImGui::SeparatorText(childName);
			ImGui::SliderFloat("child rate", &layer.childRatePerSec, 0.f, 20.f, "%.1f /s each", clampFlags);
			if (layer.childRatePerSec > 0.f)
			{
				ImGui::SliderFloat("child inherit vel", &layer.childInheritVelocity, 0.f, 1.5f, "%.2f", clampFlags);
				ImGui::SliderFloat("child until age", &layer.childUntilAge01, 0.f, 1.f, "%.2f", clampFlags);
				ImGui::SliderFloat("child spawn size", &layer.childSpawnScale, 0.f, 1.5f, "%.2f", clampFlags);
			}
		}

		if (child2Name)
		{
			ImGui::SeparatorText(child2Name);
			ImGui::SliderFloat("child2 rate", &layer.child2RatePerSec, 0.f, 10.f, "%.1f /s each", clampFlags);
			if (layer.child2RatePerSec > 0.f)
			{
				ImGui::SliderFloat("child2 inherit vel", &layer.child2InheritVelocity, 0.f, 1.5f, "%.2f", clampFlags);
				// one range: the window in the parent's life (0 = born, 1 = gone)
				ImGui::DragFloatRange2("child2 age", &layer.child2FromAge01, &layer.child2UntilAge01, 0.005f, 0.f, 1.f,
				                       "%.2f", nullptr, clampFlags);
				ImGui::SliderFloat("child2 spawn size", &layer.child2SpawnScale, 0.f, 1.5f, "%.2f", clampFlags);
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

	// sparks + the impact flash of one hit preset
	void BurstSliders(BurstDesc& burst)
	{
		ImGui::PushID("burst");

		ImGui::SliderInt("spark count", &burst.count, 0, 64, "%d", clampFlags);
		ImGui::DragFloatRange2("spark speed", &burst.minSpeed, &burst.maxSpeed, 0.1f, 0.f, 40.f, "%.1f m/s", nullptr, clampFlags);
		ImGui::DragFloatRange2("spark life", &burst.minLifeSec, &burst.maxLifeSec, 0.005f, 0.01f, 2.f, "%.2f s", nullptr, clampFlags);
		ImGui::SliderFloat("cone", &burst.coneHalfAngleDeg, 0.f, 90.f, "%.0f deg", clampFlags);
		ImGui::SliderFloat("swing bias", &burst.biasWeight, 0.f, 3.f, "%.2f", clampFlags);
		ImGui::SliderFloat("spark gravity", &burst.gravity, -10.f, 40.f, "%.1f m/s2", clampFlags);
		ImGui::SliderFloat("spark width", &burst.streakWidth, 0.005f, 0.2f, "%.3f m", clampFlags | ImGuiSliderFlags_Logarithmic);
		ImGui::SliderFloat("spark length", &burst.streakLengthSec, 0.f, 0.1f, "%.3f s", clampFlags);
		ImGui::ColorEdit4("spark colour", &burst.color.x);
		ImGui::SliderFloat("spark push out", &burst.pushOut, 0.f, 0.5f, "%.2f m", clampFlags);

		ImGui::SliderFloat("flash radius", &burst.flashRadius, 0.f, 1.f, "%.2f m (0 = off)", clampFlags);
		ImGui::SliderFloat("flash life", &burst.flashLifeSec, 0.f, 0.3f, "%.3f s", clampFlags);
		ImGui::SliderFloat("flash grow", &burst.flashSizeEndScale, 0.5f, 4.f, "x%.2f", clampFlags);
		ImGui::ColorEdit4("flash colour", &burst.flashColor.x);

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

	// ints get their own name: an int argument would be ambiguous between the float and bool AppendField overloads
	void AppendIntField(std::string& out, const char* indent, const char* name, int value)
	{
		out += indent;
		out += ".";
		out += name;
		out += " = ";
		out += std::to_string(value);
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
		AppendField(out, indent, "streakLengthM", layer.streakLengthM);
		AppendField(out, indent, "streakGrowSec", layer.streakGrowSec);
		AppendField(out, indent, "child2RatePerSec", layer.child2RatePerSec);
		AppendField(out, indent, "child2InheritVelocity", layer.child2InheritVelocity);
		AppendField(out, indent, "child2FromAge01", layer.child2FromAge01);
		AppendField(out, indent, "child2UntilAge01", layer.child2UntilAge01);
		AppendField(out, indent, "child2SpawnScale", layer.child2SpawnScale);

		out += "\t\t\t\t},\n";
	}

	// same field order as BurstDesc (designated initializers must follow declaration order)
	void AppendBurst(std::string& out, const char* name, const BurstDesc& burst)
	{
		auto indent = "\t\t\t\t\t";

		out += "\t\t\t\t.";
		out += name;
		out += " = {\n";

		AppendIntField(out, indent, "count", burst.count);
		AppendField(out, indent, "minSpeed", burst.minSpeed);
		AppendField(out, indent, "maxSpeed", burst.maxSpeed);
		AppendField(out, indent, "minLifeSec", burst.minLifeSec);
		AppendField(out, indent, "maxLifeSec", burst.maxLifeSec);
		AppendField(out, indent, "coneHalfAngleDeg", burst.coneHalfAngleDeg);
		AppendField(out, indent, "biasWeight", burst.biasWeight);
		AppendField(out, indent, "gravity", burst.gravity);
		AppendField(out, indent, "streakWidth", burst.streakWidth);
		AppendField(out, indent, "streakLengthSec", burst.streakLengthSec);
		AppendField(out, indent, "color", burst.color);
		AppendField(out, indent, "pushOut", burst.pushOut);
		AppendField(out, indent, "flashRadius", burst.flashRadius);
		AppendField(out, indent, "flashLifeSec", burst.flashLifeSec);
		AppendField(out, indent, "flashColor", burst.flashColor);
		AppendField(out, indent, "flashSizeEndScale", burst.flashSizeEndScale);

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

	if (!particleSystem)
	{
		return;
	}

	// auto test hit: one every testHitIntervalSec while ticked (independent of the test breath)
	if (isTestHitLooping)
	{
		testHitTimerSec -= deltaTime;
		if (testHitTimerSec <= 0.f)
		{
			SpawnTestHit();
			testHitTimerSec = testHitIntervalSec;
		}
	}

	const bool isEmitting = isTestLooping || testTimeLeftSec > 0.f;
	if (!isEmitting)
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
	// same wiring as FlameStream: body puffs throw off flameEmbers, dust from the start point
	particleSystem->EmitLayerAlongPath(preset.body, bodyCarry, fromPos, toPos, dir, preset.speed, deltaTime,
		&preset.flameEmbers);
	particleSystem->EmitLayerAlongPath(preset.embers, emberCarry, fromPos, toPos, dir, preset.speed, deltaTime);
	particleSystem->EmitLayerAlongPath(preset.flameDust, dustCarry, fromPos, toPos, dir, preset.speed, deltaTime);

	lastEmitPos = toPos;
	hasLastEmitPos = true;
}

// a hit in front of the camera through the real spawn path: contact testHitDistance ahead, normal toward the camera,
// swing = camera right turned by testSwingDeg in the screen plane
void VfxDebugComponent::SpawnTestHit()
{
	using namespace DirectX;

	const Camera3D& cam = owner->GetContext().cam3D;
	const XMVECTOR forward = cam.GetCamForward();
	const XMVECTOR right = cam.GetCamRight();
	const XMVECTOR up = XMVector3Cross(forward, right);
	const float swingAngle = XMConvertToRadians(testSwingDeg);

	XMFLOAT3 contact, normal, swingDir;
	XMStoreFloat3(&contact, XMLoadFloat3(&cam.pos) + forward * testHitDistance);
	XMStoreFloat3(&normal, -forward);
	XMStoreFloat3(&swingDir, right * cosf(swingAngle) + up * sinf(swingAngle));

	const int level = std::clamp(selectedHitLevel, 0, hitVfxLevelCount - 1);
	SpawnHitVfx(*particleSystem, HitVfxPresets()[level], contact, normal, swingDir, cam);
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
	LayerSliders("body", preset.body, "children: flame embers");
	LayerSliders("embers", preset.embers);
	LayerSliders("flame embers", preset.flameEmbers);
	LayerSliders("flame dust", preset.flameDust);

	ImGui::End();

	DrawHitVfxWindow();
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
	AppendLayer(out, "flameDust", preset.flameDust);
	out += "\t\t\t},\n";

	ImGui::SetClipboardText(out.c_str());
	textRenderer->Log("[VFX] copied preset '%s' as C++", preset.name);
}

// hit presets per level, edited live; test hit through the real spawn path
void VfxDebugComponent::DrawHitVfxWindow()
{
	ImGui::Begin("Hit VFX");

	selectedHitLevel = std::clamp(selectedHitLevel, 0, hitVfxLevelCount - 1);
	if (ImGui::BeginCombo("level", HitVfxLevelName(static_cast<HitVfxLevel>(selectedHitLevel))))
	{
		for (int i = 0; i < hitVfxLevelCount; i++)
		{
			if (ImGui::Selectable(HitVfxLevelName(static_cast<HitVfxLevel>(i)), i == selectedHitLevel))
			{
				selectedHitLevel = i;
			}
		}
		ImGui::EndCombo();
	}

	HitVfxPreset& preset = HitVfxPresets()[selectedHitLevel];

	ImGui::SeparatorText("Test hit");
	if (ImGui::Button("Test hit") && particleSystem)
	{
		SpawnTestHit();
	}
	ImGui::SameLine();
	ImGui::Checkbox("auto", &isTestHitLooping);
	ImGui::SameLine();
	if (ImGui::Button("Copy as C++"))
	{
		CopyHitPresetAsCpp();
	}
	ImGui::SliderFloat("swing angle", &testSwingDeg, -180.f, 180.f, "%.0f deg", clampFlags);
	ImGui::SliderFloat("hit distance", &testHitDistance, 1.f, 20.f, "%.1f m", clampFlags);
	ImGui::SliderFloat("auto every", &testHitIntervalSec, 0.1f, 3.f, "%.2f s", clampFlags);
	ImGui::SliderFloat("push out", &preset.pushOut, 0.f, 0.6f, "%.2f m (slash + dust)", clampFlags);

	ImGui::SeparatorText("Slash");
	ImGui::SliderFloat("drift", &preset.slashDriftSpeed, 0.f, 10.f, "%.2f m/s", clampFlags);
	LayerSliders("slash core", preset.slashCore);
	LayerSliders("slash glow", preset.slashGlow);

	ImGui::SeparatorText("Sparks + flash");
	BurstSliders(preset.sparks);

	ImGui::SeparatorText("Dust");
	ImGui::SliderInt("dust count", &preset.dustCount, 0, 32, "%d", clampFlags);
	ImGui::SliderFloat("dust speed", &preset.dustSpeed, 0.f, 15.f, "%.2f m/s", clampFlags);
	ImGui::SliderFloat("dust cone", &preset.dustConeDeg, 0.f, 90.f, "%.0f deg", clampFlags);
	ImGui::SliderFloat("dust swing bias", &preset.dustSwingBias, 0.f, 3.f, "%.2f", clampFlags);
	LayerSliders("dust layer", preset.dust);

	ImGui::End();
}

void VfxDebugComponent::CopyHitPresetAsCpp() const
{
	const HitVfxPreset& preset = HitVfxPresets()[std::clamp(selectedHitLevel, 0, hitVfxLevelCount - 1)];
	auto indent = "\t\t\t\t";

	// one table entry, indented for BuildHitVfxPresets' return list (declaration order)
	std::string out = "\t\t\t{\n";
	out += indent;
	out += ".name = \"";
	out += preset.name;
	out += "\",\n";
	AppendLayer(out, "slashCore", preset.slashCore);
	AppendLayer(out, "slashGlow", preset.slashGlow);
	AppendField(out, indent, "slashDriftSpeed", preset.slashDriftSpeed);
	AppendBurst(out, "sparks", preset.sparks);
	AppendLayer(out, "dust", preset.dust);
	AppendIntField(out, indent, "dustCount", preset.dustCount);
	AppendField(out, indent, "dustSpeed", preset.dustSpeed);
	AppendField(out, indent, "dustConeDeg", preset.dustConeDeg);
	AppendField(out, indent, "dustSwingBias", preset.dustSwingBias);
	AppendField(out, indent, "pushOut", preset.pushOut);
	out += "\t\t\t},\n";

	ImGui::SetClipboardText(out.c_str());
	textRenderer->Log("[VFX] copied hit preset '%s' as C++", preset.name);
}
#endif
