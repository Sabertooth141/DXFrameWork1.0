#include "DragonAI.h"
#include "DragonStates.h"
#include "LocomotionComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TransformComponent.h"

void DragonBackHopState::Enter(DragonAI& ai)
{
	SkeletalAnimatorComponent& animator = ai.GetAnimator();

	// fades tick in scaled time: x flyBackSpeed so the rise lasts riseSec (/ phase scale) for real
	animator.PlayClip(clipName, riseSec * flyBackSpeed);

	// phase 2 speeds the whole hop up, not only the clip
	airSec = (riseSec + hangSec) / baseTimeScale;

	// airtime at cruise (minus the accel loss) + half the slowdown after the handover = the distance SPACE checked
	const float hopDist = ai.GetAttackSelector().backOffCheckDist;
	const float speed = hopDist / (airSec - 0.25f * accelSec + 0.5f * slowdownSec);
	ai.GetStrafeMotion().Begin(speed, -1.f, ai.GetTransform().GetRotation().y, accelSec, slowdownSec);
}

void DragonBackHopState::Update(DragonAI& ai, float deltaTime)
{
	StrafeMotion& motion = ai.GetStrafeMotion();
	const float speed = motion.Update(deltaTime);
	if (speed > 0.f)
	{
		ai.GetLocomotion().SetMove(motion.GetDir(), speed);
	}

	// line up the breath while airborne; the locked dir keeps the hop straight
	const Perception& perception = ai.GetPerception();
	if (perception.hasTarget)
	{
		const float yaw = ai.GetTransform().GetRotation().y;
		ai.GetLocomotion().SetFacing(yaw + DirectX::XMConvertToRadians(perception.angleDeg),
			DirectX::XMConvertToRadians(turnRate));
	}

	if (ai.GetTimeInState() >= airSec)
	{
		// landing (the FlyB -> Attk1 fade) keeps the momentum: it eases out through the breath
		motion.BeginSlowdown();
		ai.RequestStateTransition(StateID::ATTACK);
	}
}

void DragonBackHopState::Exit(DragonAI& ai)
{
	// restored before ATTACK plays Attk1, so the landing fade runs at the normal scale
	ai.GetAnimator().SetTimeScale(baseTimeScale);
}