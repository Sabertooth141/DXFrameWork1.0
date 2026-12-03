#pragma once
#include <chrono>
#include <set>

#include "Camera3D.h"
#include "Camera2D.h"
#include "ConstantBuffer.h"
#include "FrameData.h"
#include "GridFloorComponent.h"
#include "GridFloorData.h"
#include "LightCBuffer.h"
#include "LightComponent.h"
#include "MeshRenderSystem.h"
#include "Renderer.h"
#include "SpriteRenderSystem.h"

class RenderSystem
{
public:
	RenderSystem(Renderer& renderer, Camera2D& cam2D, Camera3D& cam3D) : renderer(renderer), cam2D(cam2D), cam3D(cam3D),
	                                                                     lights(), lightCBuffer(renderer, LightData{}),
	                                                                     frameCBuffer(renderer, frameData, frameCBufferSlot),
	                                                                     gridCBuffer(renderer, GridFloorData{}, gridCBufferSlot),
	                                                                     startTime(std::chrono::steady_clock::now())
	{
	}

	void Register(AnimatorComponent* sprite)
	{
		spriteSystem.Register(sprite);
	}

	void Register(MeshRendererComponent* meshRenderer)
	{
		meshSystem.Register(meshRenderer);
	}

	void Register(LightComponent* lightComponent)
	{
		lights.push_back(lightComponent);
	}

	void Register(GridFloorComponent* gridFloor)
	{
		gridFloors.push_back(gridFloor);
	}

	void Unregister(GameObject* object)
	{
		spriteSystem.Unregister(object);
		meshSystem.Unregister(object);

		std::erase_if(lights, [object](const LightComponent* lightComp)
		{
			return lightComp->owner == object;
		});

		std::erase_if(gridFloors, [object](const GridFloorComponent* gridFloor)
		{
			return gridFloor->owner == object;
		});
	}

	void Render()
	{
		Render3DPass();
		Render2DPass();
	}

	const DirectX::XMFLOAT3& GetFogColor() const
	{
		return frameData.fogColor;
	}

private:
	void Render2DPass()
	{
		if (spriteSystem.IsEmpty())
		{
			return;
		}

		renderer.SetView(cam2D.GetView());
		renderer.Set2DMode();

		spriteSystem.Render();
	}

	void Render3DPass()
	{
		if (meshSystem.IsEmpty())
		{
			return;
		}

		renderer.SetView(cam3D.GetView());
		renderer.Set3DMode();

		LightData data = GetActiveLightData();
		data.camPos = cam3D.pos;
		lightCBuffer.Update(renderer, data);
		lightCBuffer.Bind(renderer);

		// floor look + its fog into the frame data
		if (const GridFloorComponent* gridFloor = GetActiveGridFloor())
		{
			frameData.fogColor = gridFloor->fogColor;
			frameData.fogStart = gridFloor->fogStart;
			frameData.fogEnd = gridFloor->fogEnd;
			gridCBuffer.Update(renderer, gridFloor->data);
		}
		gridCBuffer.Bind(renderer);

		// real time
		const std::chrono::duration<float> elapsed = std::chrono::steady_clock::now() - startTime;
		frameData.time = elapsed.count();
		frameCBuffer.Update(renderer, frameData);
		frameCBuffer.Bind(renderer);

		meshSystem.Render(renderer);
	}

	LightData GetActiveLightData()
	{
		for (const LightComponent* light : lights)
		{
			if (light->isEnabled)
			{
				return light->ToLightData();
			}
		}

		// fallback for no light situation
		LightData unlit{};
		unlit.ambient = {0.3f, 0.3f, 0.3f};
		unlit.attConst = 1.f;
		return unlit;
	}

	const GridFloorComponent* GetActiveGridFloor() const
	{
		return gridFloors.empty() ? nullptr : gridFloors.front();
	}

private:
	static constexpr UINT frameCBufferSlot = 4;
	static constexpr UINT gridCBufferSlot = 5;

	SpriteRenderSystem spriteSystem;
	MeshRenderSystem meshSystem;
	Renderer& renderer;

	Camera2D& cam2D;
	Camera3D& cam3D;

	std::vector<LightComponent*> lights;
	LightCBuffer lightCBuffer;

	std::vector<GridFloorComponent*> gridFloors;

	FrameData frameData;
	PixelConstantBuffer<FrameData> frameCBuffer;
	PixelConstantBuffer<GridFloorData> gridCBuffer;
	std::chrono::steady_clock::time_point startTime;
};
