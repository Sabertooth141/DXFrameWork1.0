#include "LocomotionComponent.h"
#include "PlayerController.h"
#include "PlayerInput.h"
#include "PlayerStates.h"
#include "SkeletalAnimatorComponent.h"

void PlayerLocomotionState::Enter(PlayerController& player)
{
	PlayerState::Enter(player);
}

void PlayerLocomotionState::Update(PlayerController& player, const PlayerIntent& intent, float deltaTime)
{
	if (intent.pressedInput != ActionButton::NONE)
	{
		player.RequestAction(intent.pressedInput, intent.moveDir, false);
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
