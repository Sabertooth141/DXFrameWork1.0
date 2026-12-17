#include "PrefabRegistry.h"

#include "AudioSourceComponent.h"
#include "BoxCollider2D.h"
#include "CameraController.h"
#include "CameraShakeEmitter.h"
#include "CharacterData.h"
#include "CycleAnimationTester.h"
#include "GameObject.h"
#include "HealthComponent.h"
#include "PhysicsTest.h"
#include "PlayerController.h"
#include "LocomotionComponent.h"
#include "DragonAI.h"
#include "EnergyBladeVfxComponent.h"
#include "FlameStream.h"
#include "FloorMarkEmitter.h"
#include "HitVfxComponent.h"
#include "HitstopComponent.h"
#include "TrailComponent.h"
#include "VFXDebugComponent.h"
#include "RecoveryComponent.h"

class DragonAI;

void RegisterPrefabs()
{
	// blocks
	PrefabRegistry::Instance().RegisterSprite("block", [](GameObject& object)
	{
		auto& anim = object.AddComponent<AnimatorComponent>(object.GetRenderer());
		anim.SetRenderLayer(RenderLayer::Default);
		anim.SetSortOrder(0);
		anim.SetStatic(L"../../assets/Sprites/jinx.jpg");

		object.GetTransform()->SetScale(0.05f);

		auto& rb = object.AddComponent<Rigidbody2DComponent>(*object.GetTransform(), 1.0f);
		rb.SetGravity(500.f);

		object.AddComponent<BoxCollider2D>(DirectX::XMFLOAT2(0.5f, 0.5f), DirectX::XMFLOAT2(0.f, 0.f), false,
		                                   *object.GetTransform());

		object.AddComponent<PhysicsTest>();
		object.SetTag(ObjectTag::BLOCK);
	});


	MaterialData mat{};
	mat.specularIntensity = 0.5f;
	mat.specularPower = 2.f;
	// plane
	MaterialData planeMat{};
	planeMat.specularIntensity = 0.5f;
	planeMat.specularPower = 2.f;
	planeMat.color = {0.2f, 0.2f, 0.2f};
	PrefabRegistry::Instance().RegisterModel("plane", "../../assets/models/FloorPlane.fbx", planeMat, [](GameObject& object)
	{
	});

	// grid floor
	PrefabRegistry::Instance().RegisterModel("gridFloor", "../../assets/models/FloorPlane.fbx", mat, [](GameObject& object)
	{
		object.AddComponent<GridFloorComponent>();
	}, L"GridFloorPixelShader.cso");

	PrefabRegistry::Instance().RegisterModel("gridCeiling", "../../assets/models/FloorPlane.fbx", mat, [](GameObject& object)
	{
		object.AddComponent<GridFloorComponent>();
	}, L"GridFloorPixelShader.cso");

	// pillar: dark silhouette outside the arena (lit shader, scaled per instance in the layout)
	MaterialData pillarMat{};
	pillarMat.color = {0.06f, 0.065f, 0.08f};
	pillarMat.specularIntensity = 0.1f;
	pillarMat.specularPower = 8.f;
	PrefabRegistry::Instance().RegisterModel("pillar", "../../assets/models/testCube.fbx", pillarMat, [](GameObject& object)
	{
	});

	// test light
	PrefabRegistry::Instance().RegisterEmtpy("testLight", [](GameObject& obj)
	{
		LightComponent& lightComp = obj.AddComponent<LightComponent>();
		lightComp.type = LightType::DIRECTIONAL;
		lightComp.color = {0.5f, 0.5f, 0.55f};
		lightComp.intensity = 1.f;
		lightComp.ambient = {0.25f, 0.25f, 0.25f};
		lightComp.rimPower = 8.f;
	});

	mat.specularIntensity = 0.5f;
	mat.specularPower = 2.f;
	mat.rimIntensity = 0.6f;
	// dragon
	PrefabRegistry::Instance().RegisterModel("dragon", "../../assets/models/scifiDragon/Mesh/Sci-Fi Dragon 4Wings Skin 1.fbx", mat, [](GameObject& object)
	{
		ApplyCharacterData(object, DragonData());
		object.SetTag(ObjectTag::ENEMY);
		object.GetComponent<MeshRendererComponent>()->doubleSided = true;
		object.SetMaterialTexture("M_SciFi_Dragon_4Wings_Armor",
		                          L"../../assets/models/scifiDragon/Textures/T_SciFi_Dragon_4Wings_Armor_BaseColor_Skin1.tga");
		object.SetMaterialTexture("M_SciFi_Dragon_4Wings_Body",
		                          L"../../assets/models/scifiDragon/Textures/T_SciFi_Dragon_4Wings_Body_BaseColor_Skin1.tga");

		//object.AddComponent<CycleAnimationTester>();
		object.AddComponent<DragonAI>();
		object.AddComponent<FlameStream>();

		auto& locomotion = object.AddComponent<LocomotionComponent>();
		locomotion.isPushedOut = false;
		locomotion.bodyRadius = 3.f;

		object.AddComponent<HealthComponent>(1000.f);
		object.AddComponent<AudioSourceComponent>();

		object.AddComponent<CameraShakeEmitter>();

		// roar: cyan ring across the arena + grey dust at the feet (marker "FloorMark roar")
		auto& floorMarks = object.AddComponent<FloorMarkEmitter>();
		floorMarks.AddPreset({
			.name = "roar",
			.mark = {
				.durationSec = 1.4f,
				.color = {0.35f, 0.9f, 1.f}, // cyan
				.radius = 18.f,
				.type = FloorMarkType::RING,
				.width = 1.2f,
				.intensity = 3.f,
			},
			.dustCount = 48,
			.dustSpeed = 70.f,
			.dustUpTiltDeg = 6.f,
			.dust = {
				.shape = ParticleShape::DISC,
				.ratePerSec = 0.f,
				.speedScaleMin = 0.6f,
				.speedScaleMax = 1.2f,
				.sideJitter = 0.4f,
				.spawnRadius = 0.12f,
				.lifeMinSec = 0.6f,
				.lifeMaxSec = 1.3f,
				.sizeStart = 0.5f,
				.sizeEnd = 4.5f,
				.streakLengthSec = 0.f,
				.drag = 3.f,
				.gravity = 1.2f, // positive: settles (embers rise, dust falls)
				.rotationSpeedMaxDeg = 50.f,
				.colorStart = {0.6f, 0.56f, 0.5f, 0.85f}, // lit dust: rgb = albedo, a = opacity
				.colorMid = {0.55f, 0.51f, 0.46f, 0.6f},
				.colorEnd = {0.5f, 0.47f, 0.43f, 0.f},
				.colorMidT = 0.35f,
				.erosion = 0.35f,
				.floorFadeHeight = 0.25f,
				.floorSpread = 0.3f,
				.isFloorColliding = true,
				.atlas = VfxAtlasId::DUST,
				.atlasCellMin = 0,
				.atlasCellMax = 10,
				.turbulenceStrength = 1.5f,
				.turbulenceScale = 0.8f,
			},
		});

		// stomp: impact ring the size of the hit sphere + a dust puff (marker "FloorMark stomp")
		floorMarks.AddPreset({
			.name = "stomp",
			.mark = {
				.durationSec = 0.6f,
				.color = {0.35f, 0.9f, 1.f},
				.radius = 6.f,
				.type = FloorMarkType::RING,
				.width = 0.8f,
				.intensity = 3.f,
			},
			.dustCount = 32,
			.dustSpeed = 30.f,
			.dustUpTiltDeg = 10.f,
			.dust = {
				.shape = ParticleShape::DISC,
				.ratePerSec = 0.f,
				.speedScaleMin = 0.6f,
				.speedScaleMax = 1.2f,
				.sideJitter = 0.4f,
				.spawnRadius = 0.12f,
				.lifeMinSec = 0.6f,
				.lifeMaxSec = 1.3f,
				.sizeStart = 0.5f,
				.sizeEnd = 4.5f,
				.streakLengthSec = 0.f,
				.drag = 3.f,
				.gravity = 1.2f, // positive: settles (embers rise, dust falls)
				.rotationSpeedMaxDeg = 50.f,
				.colorStart = {0.6f, 0.56f, 0.5f, 0.85f}, // lit dust: rgb = albedo, a = opacity
				.colorMid = {0.55f, 0.51f, 0.46f, 0.6f},
				.colorEnd = {0.5f, 0.47f, 0.43f, 0.f},
				.colorMidT = 0.35f,
				.erosion = 0.35f,
				.floorFadeHeight = 0.25f,
				.floorSpread = 0.3f,
				.isFloorColliding = true,
				.atlas = VfxAtlasId::DUST,
				.atlasCellMin = 0,
				.atlasCellMax = 10,
				.turbulenceStrength = 1.5f,
				.turbulenceScale = 0.8f,
			},
		});

		// for foot steps
		floorMarks.AddPreset({
			.name = "ripple",
			.mark = {
				.durationSec = 0.4f,
				.color = {0.35f, 0.9f, 1.f},
				.radius = 5.f,
				.type = FloorMarkType::RING,
				.width = 0.4f,
				.intensity = 2.f,
			}
		});

		// head blade red, shared by the blade and its trail (warm = danger, stands out on the cyan arena)
		constexpr DirectX::XMFLOAT4 headBladeColor{1.f, 0.18f, 0.12f, 0.9f};
		constexpr float headBladeTrailAlpha = 0.6f; // both additive and overlapping behind the blade: dimmer

		// head blade laser (Attk3 / Attk3Mirror): visual only, spans the "headBlade" hit shape
		auto& energyBlades = object.AddComponent<EnergyBladeVfxComponent>();
		energyBlades.AddBlade({
			.name = "headBlade",
			.shapeName = "headBlade",
			.color = headBladeColor,
			.mirroredClips = {"Attk3Mirror"},
		});

		// head blade swing trail: lit while the headBlade group is active, 15 % along the blade -> tip
		auto& trails = object.AddComponent<TrailComponent>();
		trails.AddTrail({
			.name = "headBlade",
			.hitGroup = "headBlade",
			.lengthSec = 0.4f,
			.color = {headBladeColor.x, headBladeColor.y, headBladeColor.z, headBladeTrailAlpha},
			.hitShape = "headBlade",
			.baseU = 0.15f,
			.tipU = 1.f,
		});

		// tail swipe (Attk2): last segment of each tail, the part that sweeps the arc
		constexpr DirectX::XMFLOAT4 tailTrailColor{1.f, 0.5f, 0.15f, 0.7f}; // amber
		trails.AddTrail({
			.name = "tailL",
			.bone = "Tail_l9",
			.hitGroup = "tail",
			.baseLocal = {0.f, 0.f, 0.f},
			.tipLocal = {0.f, 0.f, 1.f}, // = tail hitbox end
			.lengthSec = 0.3f,
			.leadSec = 0.1f,
			.color = tailTrailColor,
		});
		trails.AddTrail({
			.name = "tailR",
			.bone = "Tail_r9",
			.hitGroup = "tail",
			.baseLocal = {0.f, 0.f, 0.f},
			.tipLocal = {0.f, 0.f, -1.f}, // right chain points the other way
			.lengthSec = 0.3f,
			.leadSec = 0.1f,
			.color = tailTrailColor,
		});

		// wing swipe (Attk5): outer segment of the long finger (Wings_l3 -> Wings_l4 joint)
		trails.AddTrail({
			.name = "wingL",
			.bone = "Wings_l3",
			.hitGroup = "wingL",
			.baseLocal = {0.f, 0.f, 0.f},
			.tipLocal = {1.32f, 0.f, 0.f}, // = wingL hitbox end on Wings_l3
			.lengthSec = 0.25f,
			.leadSec = 0.1f,
			.color = {1.f, 0.32f, 0.22f, 0.8f}, // orange-red
		});
	});

	mat.rimIntensity = 0.05f;
	// player
	PrefabRegistry::Instance().RegisterModel("player", "../../assets/models/10e/mesh/violinistBaseMesh.fbx", mat, [](GameObject& object)
	{
		ApplyCharacterData(object, PlayerData());
		object.SetTag(ObjectTag::PLAYER);
		object.GetComponent<MeshRendererComponent>()->doubleSided = true;

		object.AddComponent<PlayerController>();
		auto& locomotion = object.AddComponent<LocomotionComponent>();
		locomotion.bodyCenterHeight = 0.9f; // origin is at her feet

		object.AddComponent<CameraController>();
		object.AddComponent<HealthComponent>(200.f);
		object.AddComponent<HitstopComponent>();
		object.AddComponent<HitVfxComponent>();
		object.AddComponent<RecoveryComponent>();

		auto& audioSource = object.AddComponent<AudioSourceComponent>();
		audioSource.hitDealtSFX = "hitDealt";
		audioSource.hitTakenSFX = "hitTaken";

		auto& shakeEmitter = object.AddComponent<CameraShakeEmitter>();
		shakeEmitter.isShakingOnHitDealt = true;
		shakeEmitter.isShakingOnHitTaken = true;

		auto& trails = object.AddComponent<TrailComponent>();
		trails.AddTrail({
			.name = "sword",
			.bone = "Sword1",
			.hitGroup = "sword",
			.baseLocal = {-0.11f, 0.84f, 0.69f}, // 1/4 up the blade (the hitbox starts at the grip)
			.tipLocal = {-0.14f, 0.87f, 0.72f}, // = sword hitbox end
			.color = {0.6f, 0.95f, 1.f, 0.9f}, // cyan-white
		});

		// temporary: N/B/R to look through the clips
		//object.AddComponent<CycleAnimationTester>();

		auto& floorMarks = object.AddComponent<FloorMarkEmitter>();
		// for foot steps
		floorMarks.AddPreset({
			.name = "ripple",
			.mark = {
				.durationSec = 0.4f,
				.color = {0.35f, 0.9f, 1.f},
				.radius = 2.f,
				.type = FloorMarkType::RING,
				.width = 0.2f,
				.intensity = 1.5f,
			}
		});

		floorMarks.AddPreset({
			.name = "playerStomp",
			.mark = {
				.durationSec = 0.4f,
				.color = {0.35f, 0.9f, 1.f},
				.radius = 6.f,
				.type = FloorMarkType::RING,
				.width = 0.8f,
				.intensity = 3.f,
			},
			.dustCount = 32,
			.dustSpeed = 14.f,
			.dustUpTiltDeg = 10.f,
			.dust = {
				.shape = ParticleShape::DISC,
				.ratePerSec = 0.f,
				.speedScaleMin = 0.4f,
				.speedScaleMax = 0.8f,
				.sideJitter = 0.4f,
				.spawnRadius = 0.12f,
				.lifeMinSec = 0.6f,
				.lifeMaxSec = 1.3f,
				.sizeStart = 0.5f,
				.sizeEnd = 2.f,
				.streakLengthSec = 0.f,
				.drag = 5.f,
				.gravity = 1.2f, // positive: settles (embers rise, dust falls)
				.rotationSpeedMaxDeg = 50.f,
				.colorStart = {0.6f, 0.56f, 0.5f, 0.85f}, // lit dust: rgb = albedo, a = opacity
				.colorMid = {0.55f, 0.51f, 0.46f, 0.6f},
				.colorEnd = {0.5f, 0.47f, 0.43f, 0.f},
				.colorMidT = 0.35f,
				.erosion = 0.35f,
				.floorFadeHeight = 0.25f,
				.floorSpread = 0.3f,
				.isFloorColliding = true,
				.atlas = VfxAtlasId::DUST,
				.atlasCellMin = 0,
				.atlasCellMax = 10,
				.turbulenceStrength = 1.5f,
				.turbulenceScale = 0.8f,
			},
		});
	});

	// VFX debug panel: flame presets, test breath, hitbox glow toggle
	PrefabRegistry::Instance().RegisterEmtpy("vfxDebug", [](GameObject& object)
	{
		object.AddComponent<VfxDebugComponent>();
	});
}
