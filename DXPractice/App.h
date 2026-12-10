#pragma once
#include "Window.h"
#include <string>

#include "AnimationSystem.h"
#include "AudioSystem.h"
#include "CameraShake.h"
#include "DebugRenderer.h"
#include "LightCBuffer.h"
#include "PhysicsSystem.h"
#include "RenderSystem.h"
#include "ScriptSystem.h"
#include "Timer.h"
#include "GameContext.h"
#include "TextRenderer.h"
#include "EditorUI.h"
#include "Gamepad.h"
#include "HitDetectionSystem.h"
#include "HUDSystem.h"
#include "ImGuiLayer.h"
#include "InputSettings.h"
#include "ParticleSystem.h"
#include "SceneManager.h"
#include "SkeletalAnimationSystem.h"
#include "SoundManager.h"
#include "SpringBoneSystem.h"
#include "UIRenderer.h"
#include "VfxRenderer.h"

class App
{
public:
	App(std::string cmdLine = "");
	~App();

	int Run();

private:
	void Init();
	void Update(float deltaTime);
	void HandleInput(float deltaTime);
	void Draw(float deltaTime);
	void DrawTransitionFade();
	void DebugRender(Scene& scene);
	void VFXRender(Scene& scene);
	void DebugTextRender(Scene& scene, float deltaTime);
	void DrawTextLabels(Scene& scene);
#ifndef NDEBUG
	void DrawAtlasTestGrid(VfxAtlasId atlas);
#endif

private:
	DirectX::XMFLOAT3 rotation = {};

	std::string cmdLine;

	Window wnd;
	Renderer renderer;
	DebugRenderer debugRenderer;
	VfxRenderer vfxRenderer;
	UIRenderer uiRenderer;
	TextRenderer textRenderer;
	TextRenderer uiTextRenderer;

	Timer timer;

	ScriptSystem scriptSystem;
	AnimationSystem animationSystem;
	SkeletalAnimationSystem skeletalAnimationSystem;
	RenderSystem renderSystem;
	ParticleSystem particleSystem;
	PhysicsSystem physicsSystem;
	SpringBoneSystem springBoneSystem;
	HitDetectionSystem hitDetectionSystem;
	AudioSystem audioSystem;
	HUDSystem hudSystem;

	Camera2D cam2D;
	Camera3D cam3D;
	SoundManager soundManager;
	CameraShake cameraShake{ cam3D };

	Gamepad gamepad;
	InputSettings inputSettings;

	GameContext gameContext;
	SceneManager sceneManager;
	ImGuiLayer imGui;
	EditorUI editor;

	std::unique_ptr<LightCBuffer> lightCBuffer;

	float sensitivity = 0.004f;
	bool isShowingColliders = false;

	// longest step the game takes in one frame
	static constexpr float maxFrameDt = 1.f / 15.f;
};

