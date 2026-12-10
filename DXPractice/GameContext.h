#pragma once
#include <string>

#include "InputDevice.h"

struct InputSettings;
class Gamepad;
class SpringBoneSystem;
class CameraShake;
class ParticleSystem;
class AudioSystem;
class HitDetectionSystem;
class TextRenderer;
class SkeletalAnimationSystem;
class Camera3D;
class SceneManager;
class Camera2D;
class Renderer;
class PhysicsSystem;
class ScriptSystem;
class AnimationSystem;
class RenderSystem;
class Scene;
class Keyboard;
class Mouse;
class SoundManager;

struct GameResult
{
	bool hasResult = false;
	bool isWin = false;
	float elapsedSec = 0.f;
	float targetHpRatio = 0.f;
};

struct GlobalContext
{
	// LoadingScene switches here when done; empty / unknown = "Game"
	std::string loadingTargetScene;

	GameResult result;
};

struct GameContext
{
	Renderer& renderer;
	TextRenderer& textRenderer;
	PhysicsSystem& physicsSys;
	HitDetectionSystem& hitDetectionSys;
	ScriptSystem& scriptSys;
	AnimationSystem& animationSys;
	SkeletalAnimationSystem& skeletalAnimationSys;
	RenderSystem& renderSys;
	ParticleSystem& particleSys;
	SpringBoneSystem& springBoneSys;
	AudioSystem& audioSys;
	Camera2D& cam2D;
	Camera3D& cam3D;

	Keyboard& keyboard;
	Mouse& mouse;
	Gamepad& gamepad;
	InputSettings& inputSettings;

	SoundManager& soundManager;
	CameraShake& cameraShake;

	bool wantsCursorlock = false;
	bool isDrawingHitboxGlow = false;
	int atlasTestGrid = -1; // VFX panel: -1 off, else a VfxAtlasId: every cell of that sheet in front of the camera
	InputDevice activeDevice = InputDevice::KEYBOARD_MOUSE;

	Scene* currScene = nullptr;
	SceneManager* sceneManager = nullptr;
	GlobalContext globalContext;
};
