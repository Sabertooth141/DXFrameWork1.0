#include "App.h"

#include "Collision3D.h"
#include "CollisionTests.h"
#include "EnergyBladeVfxComponent.h"
#include "GameObject.h"
#include "GameScene.h"
#include "HealthComponent.h"
#include "LoadingScene.h"
#include "Material.h"
#include "ModelReader.h"
#include "PrefabRegistry.h"
#include "ResultScene.h"
#include "TextLabel.h"
#include "WindowSettings.h"
#include "SpringBoneComponent.h"
#include "TitleScene.h"
#include "TrailComponent.h"
#include "UIStyle.h"

App::App(std::string cmdLine) : cmdLine(std::move(cmdLine)),
                                wnd(WIN_WIDTH, WIN_HEIGHT, L"DXPractice"),
                                renderer(wnd.GetRenderer()), debugRenderer(renderer),
                                vfxRenderer(renderer), uiRenderer(renderer),
                                textRenderer(renderer, L"Consolas", 18), uiTextRenderer(renderer, UIStyle::fontName, UIStyle::fontPx),
                                renderSystem(RenderSystem(renderer, cam2D, cam3D)),
                                gameContext{
	                                renderer, textRenderer, physicsSystem, hitDetectionSystem,
	                                scriptSystem, animationSystem,
	                                skeletalAnimationSystem, renderSystem, particleSystem, springBoneSystem, audioSystem,
	                                cam2D, cam3D,
	                                wnd.keyboard, wnd.mouse, gamepad, inputSettings, soundManager, cameraShake
                                },
                                sceneManager(gameContext)
{
	gameContext.sceneManager = &sceneManager;
}

App::~App()
{
}

int App::Run()
{
	Init();

	timer.Mark();
	while (true)
	{
		if (const auto exitCode = Window::ProcessMessages())
		{
			return 0;
		}

		const float deltaTime = std::min(timer.Mark(), maxFrameDt);

		gamepad.Update();
		gameContext.activeDevice = DetectActiveDevice(gameContext.activeDevice, wnd.keyboard, wnd.mouse, gamepad, inputSettings);

		HandleInput(deltaTime);
		Update(deltaTime);
		Draw(deltaTime);

		wnd.keyboard.EndFrame();
		wnd.mouse.EndFrame();
	}
}

void App::Init()
{
	sceneManager.onSceneSwitched = [this]()
	{
		hudSystem.Reset();
		cameraShake.Reset();
		particleSystem.Clear();
		renderSystem.ClearFloorMarks();
	};

	gamepad.Init(textRenderer);
	soundManager.Init(textRenderer);
	hudSystem.Init(renderer);

	RegisterPrefabs();
	RegisterCollisionTests();

	sceneManager.Register<TitleScene>("Title");
	sceneManager.Register<LoadingScene>("Loading");
	sceneManager.Register<GameScene>("Game");
	sceneManager.Register<ResultScene>("Result");
	sceneManager.RequestChange(sceneManager.IsRegistered(cmdLine) ? cmdLine : "Title");

	wnd.mouse.EnableRaw();
	imGui.Init(wnd.GetHwnd(), renderer.GetDevice().Get(), renderer.GetContext().Get());
}

void App::Update(float deltaTime)
{
	gameContext.wantsCursorlock = false;

	Scene* scene = sceneManager.GetCurrScene();
	const bool isExiting = sceneManager.GetTransitionState() == SceneManager::TransitionState::EXITING;
	if (scene && !isExiting)
	{
		if (editor.ShouldTick())
		{
			scene->Update(deltaTime);
			scene->OnUpdate(deltaTime);
			scriptSystem.Update(deltaTime);
			physicsSystem.Update(deltaTime);
			animationSystem.Update(deltaTime);
			skeletalAnimationSystem.Update(deltaTime);
			springBoneSystem.Update(deltaTime);
			audioSystem.Update();
			scriptSystem.LateUpdate(deltaTime);
			particleSystem.Update(deltaTime);
			renderSystem.UpdateFloorMarks(deltaTime);
			hitDetectionSystem.Update(deltaTime);
			hudSystem.Update(*scene, deltaTime);
			cameraShake.Update(deltaTime); // after handover from hitdetection
		}
		else
		{
			// for collider debug in editor mode
			hitDetectionSystem.UpdateShapesOnly();

			if (editor.IsEditMode())
			{
				hudSystem.Reset();
				cameraShake.Reset();
			}
		}
		scene->FlushPending();
	}
	sceneManager.Update(deltaTime); // secene switch if any

	soundManager.Update(deltaTime);
}

void App::HandleInput(float deltaTime)
{
#ifndef NDEBUG
	if (wnd.keyboard.KeyIsTriggered(VK_F1))
	{
		editor.ToggleVisible();
	}

	if (wnd.keyboard.KeyIsTriggered(VK_F2))
	{
		isShowingColliders = !isShowingColliders;
	}
#endif
}

void App::Draw(float deltaTime)
{
	const DirectX::XMFLOAT3& fogColor = renderSystem.GetFogColor();
	renderer.BeginFrame(fogColor.x, fogColor.y, fogColor.z);
	imGui.BeginFrame();
	textRenderer.Begin();
	uiTextRenderer.Begin();

	debugRenderer.Begin();
	vfxRenderer.Begin(cam3D);
	renderSystem.Render();

	if (Scene* scene = sceneManager.GetCurrScene())
	{
		VFXRender(*scene);
	}

	// bound scene light for lit dust
	renderSystem.BindSceneConstants();
	vfxRenderer.Flush(renderer, cam3D.GetView());

	// ui drawn above everything in game
	uiRenderer.Begin();
	if (Scene* scene = sceneManager.GetCurrScene())
	{
		hudSystem.Draw(*scene, textRenderer, uiRenderer, gameContext.activeDevice);
		scene->OnDrawUI(uiTextRenderer, uiRenderer);
	}
	uiRenderer.End();
	uiTextRenderer.Flush(renderer);

	DrawTransitionFade();

	if (Scene* scene = sceneManager.GetCurrScene())
	{
		DrawTextLabels(*scene);
		DebugRender(*scene);
		DebugTextRender(*scene, deltaTime);
	}

	editor.Draw(sceneManager, gameContext);

#ifndef NDEBUG
	if (editor.IsVisible())
	{
		scriptSystem.DrawDebugUI();
	}
#endif

	const bool wantCursorLock = editor.WantsCursorLocked() || gameContext.wantsCursorlock;

	// true means mismatch -> change to lock / unlock
	if (wantCursorLock == wnd.CursorEnabled())
	{
		if (wantCursorLock)
		{
			wnd.DisableCursor();
		}
		else
		{
			wnd.EnableCursor();
		}
	}

	wnd.UpdateCursorLock();
	imGui.SetCursorEnabled(!gameContext.wantsCursorlock);

	debugRenderer.Flush3D(renderer, cam3D.GetView());
	debugRenderer.Flush(renderer);
	textRenderer.Flush(renderer);

	imGui.EndFrame();
	renderer.EndFrame();
}

void App::DrawTransitionFade()
{
	float alpha = 0.f;
	switch (sceneManager.GetTransitionState())
	{
	case SceneManager::TransitionState::EXITING:
		alpha = sceneManager.GetTransitionProgress();
		break;
	case SceneManager::TransitionState::ENTERING:
		alpha = 1.f - sceneManager.GetTransitionProgress();
		break;
	default:
		break;
	}

	if (alpha <= 0.f)
	{
		return;
	}

	uiRenderer.Begin();
	uiRenderer.DrawRect({0.f, 0.f}, {static_cast<float>(WIN_WIDTH), static_cast<float>(WIN_HEIGHT)},
	                    {0.f, 0.f, 0.f, alpha});
	uiRenderer.End();
}

void App::DebugRender(Scene& scene)
{
	// 当たり判定の枠を表示
	for (auto& go : scene.GetObjects())
	{
		if (auto* col = go->GetComponent<BoxCollider2D>())
		{
			debugRenderer.DrawBox(
				col->GetWorldOBB().GetCorners(),
				{0, 1, 0, 1});
		}
	}

#ifndef NDEBUG
	// spring bones: the inspector's toggles, or everything with F2
	for (auto& object : scene.GetObjects())
	{
		if (const auto* springBones = object->GetComponent<SpringBoneComponent>())
		{
			springBones->DrawDebug(debugRenderer, isShowingColliders);
		}
	}
#endif

	if (!isShowingColliders)
	{
		return;
	}

#ifndef NDEBUG
	scriptSystem.DrawDebugGizmos(debugRenderer);
#endif

	for (auto& object : scene.GetObjects())
	{
		if (const auto* volume = object->GetComponent<HitVolumeComponent>())
		{
			volume->DrawDebug(debugRenderer);
		}
	}

	// temp for testing
	for (auto& object : scene.GetObjects())
	{
		const auto* animator = object->GetComponent<SkeletalAnimatorComponent>();
		if (!animator)
		{
			continue;
		}

		const Skeleton& skeleton = animator->GetSkeleton();
		for (int i = 0; i < static_cast<int>(skeleton.nodes.size()); i++)
		{
			const int parent = skeleton.nodes[i].parent;

			if (parent < 0)
			{
				continue;
			}

			DirectX::XMFLOAT3 from, to;
			DirectX::XMStoreFloat3(&from, animator->GetNodeWorldMatrix(parent).r[3]);
			DirectX::XMStoreFloat3(&to, animator->GetNodeWorldMatrix(i).r[3]);
			debugRenderer.DrawLine3D(from, to, {1.f, 0.f, 1.f, 1.f});
		}
	}
}

void App::VFXRender(Scene& scene)
{
	for (auto& object : scene.GetObjects())
	{
		if (gameContext.isDrawingHitboxGlow)
		{
			if (const auto* volume = object->GetComponent<HitVolumeComponent>())
			{
				volume->DrawVFX(vfxRenderer);
			}
		}

		if (const auto* energyBlade = object->GetComponent<EnergyBladeVfxComponent>())
		{
			energyBlade->DrawVFX(vfxRenderer);
		}

		if (const auto* trail = object->GetComponent<TrailComponent>())
		{
			trail->DrawVFX(vfxRenderer);
		}
	}

	particleSystem.Draw(vfxRenderer);

#ifndef NDEBUG
	if (gameContext.atlasTestGrid >= 0 && gameContext.atlasTestGrid < vfxAtlasCount)
	{
		DrawAtlasTestGrid(static_cast<VfxAtlasId>(gameContext.atlasTestGrid));
	}
#endif
}

void App::DebugTextRender(Scene& scene, float deltaTime)
{
	if (editor.IsEditMode())
	{
		textRenderer.DebugLine(TextColor::Yellow, "EDIT MODE - game stopped (F1 > Play)");
	}
	textRenderer.DrawLog(deltaTime);
}

void App::DrawTextLabels(Scene& scene)
{
	const DirectX::XMFLOAT2 camPos = cam2D.GetPosition();

	for (const auto& obj : scene.GetObjects())
	{
		const auto& textLabel = obj->GetComponent<TextLabel>();

		if (!textLabel || textLabel->text.empty())
		{
			continue;
		}

		if (textLabel->isDrawingScreen)
		{
			textRenderer.DrawScreen(textLabel->text, textLabel->posOffset);
		}
		else
		{
			const DirectX::XMFLOAT3 pos = obj->GetTransform()->GetPosition();
			textRenderer.DrawWorld(textLabel->text, {
				                       pos.x + textLabel->posOffset.x,
				                       pos.y + textLabel->posOffset.y
			                       });
		}
	}
}

#ifndef NDEBUG
// every cell of one atlas once, laid out like the sheet (cell 0 top-left) in front of the camera: checks the cell mapping.
// square cells as billboards, long cells (slash) as left -> right streaks (also checks the streak uv along the length)
void App::DrawAtlasTestGrid(VfxAtlasId atlas)
{
	using namespace DirectX;

	constexpr float distance = 8.f;
	constexpr float gridWidth = 8.f; // m: the whole grid fits in this box
	constexpr float gridHeight = 5.2f;
	constexpr float cellFill = 0.9f; // rest of each slot = gap between cells

	const VfxAtlasInfo& info = GetVfxAtlas(atlas);
	const float aspect = VfxAtlasCellAspect(atlas);

	// one slot per cell, as big as both box sides allow
	const float slotHeight = (std::min)(gridHeight / static_cast<float>(info.rows),
		gridWidth / (static_cast<float>(info.columns) * aspect));
	const float slotWidth = slotHeight * aspect;
	const float cellHeight = slotHeight * cellFill;
	const float cellWidth = slotWidth * cellFill;

	// same camera axes as VfxRenderer::Begin
	const XMVECTOR forward = cam3D.GetCamForward();
	const XMVECTOR right = cam3D.GetCamRight();
	const XMVECTOR up = XMVector3Cross(forward, right);
	const XMVECTOR center = XMLoadFloat3(&cam3D.pos) + forward * distance;
	const float halfSpanX = 0.5f * static_cast<float>(info.columns - 1);
	const float halfSpanY = 0.5f * static_cast<float>(info.rows - 1);

	const XMFLOAT4 white{ 1.f, 1.f, 1.f, 1.f };
	const XMFLOAT4 noParams{ 0.f, 0.f, 0.f, 0.f };

	for (int cell = 0; cell < VfxAtlasCellCount(atlas); cell++)
	{
		const float column = static_cast<float>(cell % info.columns) - halfSpanX;
		const float row = static_cast<float>(cell / info.columns) - halfSpanY;
		const XMVECTOR cellCenter = center + right * (column * slotWidth) - up * (row * slotHeight);

		if (info.columns == info.rows)
		{
			XMFLOAT3 pos;
			XMStoreFloat3(&pos, cellCenter);
			vfxRenderer.DrawBillboard(pos, cellHeight * 0.5f, white, 0.f, noParams, cell, atlas);
			continue;
		}

		XMFLOAT3 tail;
		XMFLOAT3 head;
		XMStoreFloat3(&tail, cellCenter - right * (cellWidth * 0.5f));
		XMStoreFloat3(&head, cellCenter + right * (cellWidth * 0.5f));
		vfxRenderer.DrawStreak(tail, head, cellHeight, white, noParams, cell, atlas);
	}
}
#endif