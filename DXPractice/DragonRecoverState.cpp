#include "DragonAI.h"
#include "DragonStates.h"
#include "LocomotionComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TransformComponent.h"

void DragonRecoverState::Enter(DragonAI& ai)
{
	ai.GetAnimator().PlayClip(clipName);

	waitSec = 0.f;
	const int attkIndex = ai.GetCurrAttkIndex();
	if (attkIndex >= 0)
	{
		const AttackOption& option = ai.GetAttackSelector().GetOption(attkIndex);
		if (ai.HasAttackHit())
		{
			waitSec = option.recoverSec;
		}
		else
		{
			waitSec = option.whiffRecoverSec;
		}

		waitSec *= ai.GetActionRecoverScale();
	}

	StrafeMotion& motion = ai.GetStrafeMotion();
	motion.BeginSlowdown();
	waitSec = std::max(waitSec, motion.GetSlowdownLeft());
}

void DragonRecoverState::Update(DragonAI& ai, float deltaTime)
{
	StrafeMotion& motion = ai.GetStrafeMotion();
	const float speed = motion.Update(deltaTime);

	if (speed > 0.f)
	{
		const float yaw = ai.GetTransform().GetRotation().y;
		ai.GetLocomotion().SetMove(motion.GetDir(yaw), speed);
	}

	if (ai.GetTimeInState() >= waitSec)
	{
		ai.RequestStateTransition(StateID::IDLE);
	}
}