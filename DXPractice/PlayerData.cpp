#include "ActionData.h"
#include "CharacterData.h"
#include "PlayerMoveData.h"
#include "SkeletalAnimatorComponent.h"


// 10E, The Violinist: UE nodachi clips retargeted with Maya HumanIK
namespace
{
	CharacterData BuildPlayerData()
	{
		CharacterData data;
		data.scale = 0.82f; // ~2.1 m tall at 1.0 -> ~1.75 m
		data.modelRotationDeg = {0.f, 0.f, 180.f}; // file flips the skeleton 180 deg on x
		data.animDir = "../../assets/models/10e/animations/";
		data.initialClip = "IdleCombat";
		data.hitVolumePath = "../../data/hitvolumes/player.json";
		data.animSetPath = "../../data/animsets/player.json";
		data.springBonePath = "../../data/springbones/player.json";

		// fallback until player.json is saved: one hurtbox from the shins to the head (metres, not scaled)
		data.shapes = {
			{
				.role = HitVolumeRole::HURTBOX, .name = "body",
				.localCenterA = {0.f, 0.35f, 0.f}, .localCenterB = {0.f, 1.4f, 0.f}, .radius = 0.3f
			}
		};

		data.clips = {
			{"IdleCombat", true},
			{"RunStart", false}, {"RunLoop", true}, {"RunStop", false},
			{"RunFastStart", false}, {"RunFastLoop", true}, {"RunFastStop", false},
			{"RollF_RM", false},
			{"RunAttk1_RM", false},
			{"Combo1Attk1_RM", false}, {"Combo1Attk2_RM", false}, {"Combo1Attk3_RM", false}, {"Combo1Attk4_RM", false},
			{"Combo2Attk1_RM", false}, {"Combo2Attk2_RM", false}, {"Combo2Attk3_RM", false}, {"Combo2Attk4_RM", false},
			{"Combo3Attk1", false}, {"Combo3Attk2", false}, {"Combo3Attk3", false}, {"Combo3Attk4", false},
			{"Death_RM", false}, {"GetUpB", false},
		};

		data.rootMotionNode = "spine";
		data.rootMotionAnchorClip = "IdleCombat";
		for (const ClipDef& clip : data.clips)
		{
			if (std::string_view(clip.name).ends_with("_RM"))
			{
				data.rootMotionClips.push_back({clip.name, RootMotionMode::TRANSLATION_XZ});
			}
		}

		data.rootMotionClips.push_back({"GetUpB", RootMotionMode::TRANSLATION_XZ});

		return data;
	}

	// actual actions
	std::vector<ActionDef> BuildPlayerActions()
	{
		return {
			// openers fade in from whatever loop is playing; chained hits start on an identical frame -> no fade.
			// hitVfx follows the hitstop: 0.05-0.06 LIGHT (default), 0.07-0.10 MEDIUM, 0.15 HEAVY
			{.name = "Combo1Attk1", .clip = "Combo1Attk1_RM", .damageScale = 1.2f, .hitstopSec = 0.06f},
			{.name = "Combo1Attk2", .clip = "Combo1Attk2_RM", .fadeInSec = 0.f, .damageScale = 1.4f, .hitstopSec = 0.08f, .hitVfx = HitVfxLevel::MEDIUM},
			{.name = "Combo1Attk3", .clip = "Combo1Attk3_RM", .fadeInSec = 0.f, .damageScale = 1.5f, .hitstopSec = 0.1f, .hitVfx = HitVfxLevel::MEDIUM},
			{.name = "Combo1Attk4", .clip = "Combo1Attk4_RM", .fadeInSec = 0.f, .damageScale = 2.f, .hitstopSec = 0.15f, .hitShake = CameraShakeLevel::MEDIUM, .hitVfx = HitVfxLevel::HEAVY},

			{.name = "Combo2Attk1", .clip = "Combo2Attk1_RM", .damageScale = 1.f, .hitstopSec = 0.05f},
			{.name = "Combo2Attk2", .clip = "Combo2Attk2_RM", .fadeInSec = 0.f, .damageScale = 1.2f, .hitstopSec = 0.07f, .hitVfx = HitVfxLevel::MEDIUM},
			{.name = "Combo2Attk3", .clip = "Combo2Attk3_RM", .fadeInSec = 0.f, .damageScale = 1.3f, .hitstopSec = 0.09f, .hitVfx = HitVfxLevel::MEDIUM},
			{.name = "Combo2Attk4", .clip = "Combo2Attk4_RM", .fadeInSec = 0.f, .damageScale = 1.3f, .hitstopSec = 0.1f, .hitShake = CameraShakeLevel::MEDIUM, .hitVfx = HitVfxLevel::MEDIUM},

			// sprint lunge: its first frame IS a RunFastLoop frame, so the default fade is enough
			{.name = "RunAttk1", .clip = "RunAttk1_RM", .damageScale = 1.5f, .hitstopSec = 0.1f, .hitShake = CameraShakeLevel::MEDIUM, .hitVfx = HitVfxLevel::MEDIUM},

			// one roll clip, three entry points: start on the frame closest to the pose we come from (measured from the FBX).
			// rootMotionScale puts back the distance the skipped start would have covered (474 cm total)
			{.name = "RollF", .clip = "RollF_RM"},
			{.name = "RollFRun", .clip = "RollF_RM", .rootMotionScale = 1.03f, .startSec = 0.07f},
			{.name = "RollFSprint", .clip = "RollF_RM", .rootMotionScale = 1.13f, .startSec = 0.17f},
		};
	}

	// player attack options
	std::vector<PlayerMove> BuildPlayerMoves()
	{
		return {
			// 1 - 1 - 2 - 2
			{.name = "Combo1Attk1", .action = "Combo1Attk1", .nextOnAttack = "Combo1Attk2"},
			{.name = "Combo1Attk2", .action = "Combo1Attk2", .nextOnAttack2 = "Combo1Attk3"},
			{.name = "Combo1Attk3", .action = "Combo1Attk3", .nextOnAttack2 = "Combo1Attk4"},
			{.name = "Combo1Attk4", .action = "Combo1Attk4"},

			// 2 - 1 - 1 - 2
			{.name = "Combo2Attk1", .action = "Combo2Attk1", .nextOnAttack = "Combo2Attk2"},
			{.name = "Combo2Attk2", .action = "Combo2Attk2", .nextOnAttack = "Combo2Attk3"},
			{.name = "Combo2Attk3", .action = "Combo2Attk3", .nextOnAttack2 = "Combo2Attk4"},
			{.name = "Combo2Attk4", .action = "Combo2Attk4"},

			// lands crouched, not on Combo1Attk2's start pose: blend into the follow-up
			{.name = "RunAttk1", .action = "RunAttk1", .nextOnAttack2 = "Combo1Attk2", .chainFadeSec = 0.2f},

			{.name = "RollF", .action = "RollF", .nextOnAttack = "RunAttk1", .nextOnAttack2 = "RunAttk1", .chainFadeSec = 0.15f},
			{.name = "RollFRun", .action = "RollFRun", .nextOnAttack = "RunAttk1", .nextOnAttack2 = "RunAttk1", .chainFadeSec = 0.15f},
			{.name = "RollFSprint", .action = "RollFSprint", .nextOnAttack = "RunAttk1", .nextOnAttack2 = "RunAttk1", .chainFadeSec = 0.15f},
		};
	}
}

const CharacterData& PlayerData()
{
	static const CharacterData data = BuildPlayerData();
	return data;
}

const std::vector<ActionDef>& PlayerActionData()
{
	static const std::vector<ActionDef> actions = BuildPlayerActions();
	return actions;
}

const std::vector<PlayerMove>& PlayerMoveData()
{
	static const std::vector<PlayerMove> moves = BuildPlayerMoves();
	return moves;
}
