#include <algorithm>
#include <string>

#include "LocomotionComponent.h"
#include "PlayerController.h"
#include "PlayerInput.h"
#include "PlayerStates.h"
#include "RecoveryComponent.h"
#include "SkeletalAnimatorComponent.h"

void PlayerLocomotionState::Enter(PlayerController& player)
{
	PlayerState::Enter(player);

	sprintGraceTimer = 0.f; // coming back from an action / knockdown is never "after sprint"
}

void PlayerLocomotionState::Update(PlayerController& player, const PlayerIntent& intent, float deltaTime)
{
	if (intent.isRecoverPressed)
	{
		if (RecoveryComponent* recovery = player.GetRecovery())
		{
			recovery->TryUse();
		}
	}

	const MoveEntry clipEntry = ReadEntry(player);
	if (clipEntry == MoveEntry::SPRINTING)
	{
		sprintGraceTimer = sprintGraceSec;
	}
	else
	{
		sprintGraceTimer = (std::max)(0.f, sprintGraceTimer - deltaTime);
	}

	if (intent.pressedInput != ActionButton::NONE)
	{
		MoveEntry entry = clipEntry;
		// let go of sprint and attack in the same breath: still the running attack
		if (intent.pressedInput == ActionButton::ATTACK1 && sprintGraceTimer > 0.f)
		{
			entry = MoveEntry::SPRINTING;
		}

		player.RequestAction(intent.pressedInput, intent.moveDir, false, entry);
		return;
	}

	if (!intent.HasMove())
	{
		PlayLocomotionClip(player, idleClip);
		return;
	}

	LocomotionComponent& locomotion = player.GetLocomotion();

	const DirectX::XMFLOAT3& dir = intent.moveDir;
	if (intent.isSprinting)
	{
		locomotion.SetMove(dir, sprintSpeed);
		PlayLocomotionClip(player, sprintClip);
	}
	else
	{
		locomotion.SetMove(dir, runSpeed);
		PlayLocomotionClip(player, runClip);
	}
	locomotion.SetFacing(atan2f(dir.x, dir.z), turnSpeed);
}

void PlayerLocomotionState::PlayLocomotionClip(PlayerController& player, const char* clipName) const
{
	SkeletalAnimatorComponent& animator = player.GetAnimator();
	if (animator.GetCurrClipName() != clipName)
	{
		animator.PlayClip(clipName, locomotionFadeSec);
	}
}

// the loop clip on screen = the pose a move starts from (not the stick: the body lags the input by the fade)
MoveEntry PlayerLocomotionState::ReadEntry(const PlayerController& player) const
{
	const std::string& clipName = player.GetAnimator().GetCurrClipName();
	if (clipName == sprintClip)
	{
		return MoveEntry::SPRINTING;
	}
	if (clipName == runClip)
	{
		return MoveEntry::RUNNING;
	}
	return MoveEntry::STANDING;
}