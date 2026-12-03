#include "GridFloorComponent.h"

#include <imgui.h>

#include "GameContext.h"
#include "RenderSystem.h"

void GridFloorComponent::OnAttach(GameContext& context)
{
	MonoBehavior::OnAttach(context);

	context.renderSys.Register(this);
}

#ifndef NDEBUG
void GridFloorComponent::DrawDebugUI()
{
	ImGui::Begin("Grid floor");

	ImGui::SeparatorText("Colours");
	ImGui::ColorEdit3("floor", &data.floorColor.x);
	ImGui::ColorEdit3("lines", &data.lineColor.x);

	ImGui::SeparatorText("Minor grid");
	ImGui::SliderFloat("cell##minor", &data.minorCellSize, 0.25f, 5.f, "%.2f m");
	ImGui::SliderFloat("width##minor", &data.minorLineWidth, 0.002f, 0.2f, "%.3f m", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("intensity##minor", &data.minorIntensity, 0.f, 2.f, "%.2f");

	ImGui::SeparatorText("Major grid");
	ImGui::SliderFloat("cell##major", &data.majorCellSize, 1.f, 20.f, "%.1f m");
	ImGui::SliderFloat("width##major", &data.majorLineWidth, 0.002f, 0.2f, "%.3f m", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("intensity##major", &data.majorIntensity, 0.f, 2.f, "%.2f");

	ImGui::SeparatorText("Pulses");
	ImGui::SliderFloat("speed##pulse", &data.pulseSpeed, 0.f, 30.f, "%.1f m/s");
	ImGui::SliderFloat("length##pulse", &data.pulseLength, 0.25f, 20.f, "%.2f m");
	ImGui::SliderFloat("spacing##pulse", &data.pulseSpacing, 5.f, 120.f, "%.0f m");
	ImGui::SliderFloat("density##pulse", &data.pulseDensity, 0.f, 1.f, "%.2f");
	ImGui::SliderFloat("intensity##pulse", &data.pulseIntensity, 0.f, 4.f, "%.2f");
	data.pulseLength = (std::min)(data.pulseLength, data.pulseSpacing); // a pulse can't be longer than its repeat

	ImGui::SeparatorText("Ring wave");
	ImGui::SliderFloat("period##ring", &data.ringPeriod, 0.5f, 20.f, "%.1f s");
	ImGui::SliderFloat("speed##ring", &data.ringSpeed, 0.f, 40.f, "%.1f m/s");
	ImGui::SliderFloat("width##ring", &data.ringWidth, 0.05f, 5.f, "%.2f m", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("intensity##ring", &data.ringIntensity, 0.f, 4.f, "%.2f");

	ImGui::SeparatorText("Boundary");
	ImGui::SliderFloat("radius##boundary", &data.boundaryRadius, 10.f, 50.f, "%.2f m"); // keep 30: LocomotionComponent::arenaRadius
	ImGui::SliderFloat("width##boundary", &data.boundaryWidth, 0.01f, 1.f, "%.3f m", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("intensity##boundary", &data.boundaryIntensity, 0.f, 4.f, "%.2f");

	ImGui::SeparatorText("Glow");
	ImGui::SliderFloat("width##glow", &data.glowWidth, 0.01f, 1.f, "%.3f m", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderFloat("intensity##glow", &data.glowIntensity, 0.f, 2.f, "%.2f");

	ImGui::SeparatorText("Fog");
	ImGui::ColorEdit3("colour##fog", &fogColor.x);
	ImGui::SliderFloat("start##fog", &fogStart, 0.f, 100.f, "%.1f m");
	ImGui::SliderFloat("end##fog", &fogEnd, 0.f, 100.f, "%.1f m");
	fogEnd = (std::max)(fogEnd, fogStart + 0.1f); // smoothstep(start, end) is undefined when start >= end

	ImGui::End();
}
#endif
