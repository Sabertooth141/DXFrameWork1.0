#include "DragonAttackData.h"

const std::vector<AttackOption>& DragonAttackData()
{
	static const std::vector<AttackOption> attacks = []
	{
		std::vector<AttackOption> attkList;

		// behind: the answer to a player hugging the tail
		// back whole sector
		attkList.push_back({
			.name = "tailSwipe", .action = "Attk2", .priority = 5, .cooldownSec = 8.f,
			.minRange = 3.f, .maxRange = 8.f, .sectors = sectorBack,
			.trackSpeedDeg = 0.f, .recoverSec = 0.8f, .whiffRecoverSec = 1.6f, .hitboxGroup = "tail", .followUps = {"headBladeTailFollow"}
		});

		// close range
		// front whole sector
		attkList.push_back({
			.name = "wingSlam", .action = "Attk5", .priority = 4, .cooldownSec = 8.f,
			.minRange = 2.f, .maxRange = 10.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.8f, .whiffRecoverSec = 1.f, .hitboxGroup = "wingL", .followUps = {"headBladeFollow"}
		});

		// close
		// front && left whole sector
		attkList.push_back({
			.name = "headBlade", .action = "Attk3", .priority = 3, .cooldownSec = 6.f,
			.minRange = 3.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft,
			.trackSpeedDeg = 90.f, .recoverSec = 0.6f, .whiffRecoverSec = 1.f, .hitboxGroup = "headBlade", .followUps = {"wingSlamFollow"}
		});

		// close
		// front sector
		attkList.push_back({
			.name = "breathFan", .action = "Attk4", .priority = 1, .cooldownSec = 6.f,
			.minRange = 4.f, .maxRange = 9.f, .sectors = sectorFront,
			.trackSpeedDeg = 30.f, .recoverSec = 1.5f, .whiffRecoverSec = 2.2f, .hitboxGroup = "breath"
		});

		// mid range
		// dead ahead
		attkList.push_back({
			.name = "breathLine", .action = "Attk1", .priority = 2, .cooldownSec = 12.f,
			.minRange = 7.0f, .maxRange = 15.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.6f, .hitboxGroup = "breath"
		});

		// back-off: player hugging the front, nothing else usable at this distance
		// slides ~4.6 m back during the Attk1 windup, then breathes
		attkList.push_back({
			.name = "backStepBreath", .action = "Attk1", .priority = 10, .cooldownSec = 10.f,
			.minRange = 0.f, .maxRange = 8.f, .sectors = sectorFront | sectorLeft | sectorRight, .isBackOff = true,
			.trackSpeedDeg = 60.f, .recoverSec = 0.3f, .whiffRecoverSec = 0.6f, .hitboxGroup = "breath",
			.attackMotion = {
				.startEvent = "BackStepStart", .endEvent = "BackStepEnd",
				.speed = 20.5f, .forward = -1.f, .accelSec = 0.15f, .slowdownSec = 0.5f,
				.checkDist = 5.f
			}
		});

		// follow-ups: only reachable from a ComboWindow -----------------------------------------
		// headBlade -> wing slam
		attkList.push_back({
			.name = "wingSlamFollow", .action = "Attk5", .priority = 1, .cooldownSec = 0.f, .startTimeSec = 0.5f,
			.minRange = 2.f, .maxRange = 10.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.8f, .whiffRecoverSec = 1.f, .hitboxGroup = "wingL",
			.isOpener = false
		});

		// wingSlam -> head blade
		attkList.push_back({
			.name = "headBladeFollow", .action = "Attk3", .priority = 1, .cooldownSec = 0.f,
			.minRange = 2.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft,
			.trackSpeedDeg = 90.f, .recoverSec = 0.6f, .whiffRecoverSec = 1.f, .hitboxGroup = "headBlade",
			.followUps = {"breathFanFollow"}, .isOpener = false
		});

		// phase 2 only ---------------------------------------------------
		// tailSwipe -> head blade, if the player came to the front / left during the swipe
		attkList.push_back({
			.name = "headBladeTailFollow", .action = "Attk3", .priority = 1, .cooldownSec = 0.f,
			.minRange = 2.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft, .phases = ToPhaseBit(2),
			.trackSpeedDeg = 90.f, .recoverSec = 0.6f, .whiffRecoverSec = 1.f, .hitboxGroup = "headBlade",
			.followUps = {"breathFanFollow"}, .isOpener = false
		});

		// third hit after either head blade follow-up
		attkList.push_back({
			.name = "breathFanFollow", .action = "Attk4", .priority = 1, .cooldownSec = 0.f,
			.minRange = 4.f, .maxRange = 8.f, .sectors = sectorFront, .phases = ToPhaseBit(2),
			.trackSpeedDeg = 30.f, .recoverSec = 1.5f, .whiffRecoverSec = 2.2f, .hitboxGroup = "breath",
			.isOpener = false
		});

		return attkList;
	}();

	return attacks;
}
