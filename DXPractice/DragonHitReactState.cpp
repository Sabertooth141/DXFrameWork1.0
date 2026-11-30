#include "DragonAI.h"
#include "DragonPerception.h"
#include "DragonStates.h"
#include "LocomotionComponent.h"
#include "SkeletalAnimatorComponent.h"
#include "TextRenderer.h"

namespace 
{
	constexpr const char* staggerF = "GetHitF";
	constexpr const char* staggerB = "GetHitB";

}

void DragonHitReactState::Enter(DragonAI& ai)
{
	const DirSector dir = ai.GetStaggerDir();

	const char* clipName = staggerF;
	switch (dir)
	{
	case DirSector::FRONT:
	case DirSector::LEFT:
	case DirSector::RIGHT:
		clipName = staggerF;
		break;
	case DirSector::BACK:
		clipName = staggerB;
		break;
	}

	isPlaying = ai.GetAnimator().PlayClip(clipName, 0.1f, 0.2f);

#ifndef NDEBUG
	ai.textRenderer->Log("[DragonAI] hit react %s -> %s", ToString(dir), clipName);
#endif

}

void DragonHitReactState::Update(DragonAI& ai, float deltaTime)
{
	// back stagger has root motion
	ai.GetLocomotion().AddMove(ai.GetAnimator().GetRootMoveDelta());

	if (!isPlaying || ai.GetAnimator().IsFinished())
	{
		ai.RequestStateTransition(StateID::IDLE);
	}
}
