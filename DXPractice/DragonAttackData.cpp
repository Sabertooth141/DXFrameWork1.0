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
			.minRange = 2.f, .maxRange = 8.f, .sectors = sectorBack,
			.trackSpeedDeg = 0.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.5f, .hitboxGroup = "tail", .followUps = {"headBladeTailFollow"}
		});

		// close range
		// front whole sector
		attkList.push_back({
			.name = "wingSlam", .action = "Attk5", .priority = 4, .cooldownSec = 8.f,
			.minRange = 2.f, .maxRange = 10.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.3f, .whiffRecoverSec = 0.5f, .hitboxGroup = "wingL", .followUps = {"headBladeFollow"}
		});

		// close
		// front && left whole sector
		attkList.push_back({
			.name = "headBlade", .action = "Attk3", .priority = 3, .cooldownSec = 8.f,
			.minRange = 0.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft,
			.trackSpeedDeg = 90.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.5f, .hitboxGroup = "headBlade", .followUps = {"wingSlamFollow"}
		});

		// right: mirrored head blade (Attk3Mirror.fbx), the right-side twin of headBlade
		attkList.push_back({
			.name = "headBladeR", .action = "Attk3Mirror", .priority = 3, .cooldownSec = 8.f,
			.minRange = 0.f, .maxRange = 7.f, .sectors = sectorRight,
			.trackSpeedDeg = 90.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.5f, .hitboxGroup = "headBlade",
			.followUps = {"wingSlamFollow"}
		});

		// close
		// front sector
		attkList.push_back({
			.name = "breathFan", .action = "Attk4", .priority = 1, .cooldownSec = 6.f,
			.minRange = 4.f, .maxRange = 9.f, .sectors = sectorFront,
			.trackSpeedDeg = 30.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.6f, .hitboxGroup = "breath"
		});

		// close, all around: Rathalos style hop + slam, the answer to a player under her
		attkList.push_back({
			.name = "stompRise", .action = "StompRise", .priority = 6, .cooldownSec = 10.f, .startTimeSec = 0.25f,
			.minRange = 0.f, .maxRange = 5.f, .sectors = sectorFront | sectorLeft | sectorRight | sectorBack,
			.trackSpeedDeg = 45.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.2f,
			.followUps = {"stompSlam"}, .isLinkedFollowUp = true
		});
		// second half of stompRise (linked: always chained at the peak)
		attkList.push_back({
			.name = "stompSlam", .action = "StompSlam", .priority = 1, .cooldownSec = 0.f, .startTimeSec = 0.7f,
			.minRange = 0.f, .maxRange = 99.f, .sectors = sectorFront | sectorLeft | sectorRight | sectorBack,
			.trackSpeedDeg = 0.f, .recoverSec = 0.4f, .whiffRecoverSec = 1.0f, .hitboxGroup = "stomp",
			.isOpener = false
		});

		// mid range
		// dead ahead
		attkList.push_back({
			.name = "breathLine", .action = "Attk1", .priority = 2, .cooldownSec = 7.f,
			.minRange = 7.0f, .maxRange = 15.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.4f, .hitboxGroup = "breath"
		});

		// back-off: player hugging the front, nothing else usable at this distance
		attkList.push_back({
			.name = "backStepBreath", .action = "Attk1", .priority = 10, .cooldownSec = 6.f, .startTimeSec = 0.6f,
			.minRange = 0.f, .maxRange = 8.f, .sectors = sectorFront | sectorLeft | sectorRight, .isBackOff = true,
			.trackSpeedDeg = 60.f, .recoverSec = 0.1f, .whiffRecoverSec = 0.2f, .hitboxGroup = "breath"
		});

		// follow-ups: only reachable from a ComboWindow -----------------------------------------
		// headBlade -> wing slam
		attkList.push_back({
			.name = "wingSlamFollow", .action = "Attk5", .priority = 1, .cooldownSec = 0.f, .startTimeSec = 0.5f,
			.minRange = 2.f, .maxRange = 10.f, .sectors = sectorFront,
			.trackSpeedDeg = 60.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.4f, .hitboxGroup = "wingL",
			.isOpener = false
		});

		// wingSlam -> head blade
		attkList.push_back({
			.name = "headBladeFollow", .action = "Attk3", .priority = 1, .cooldownSec = 0.f,
			.minRange = 2.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft,
			.trackSpeedDeg = 90.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.4f, .hitboxGroup = "headBlade",
			.followUps = {"breathFanFollow"}, .isOpener = false
		});

		// phase 2 only ---------------------------------------------------
		// tailSwipe -> head blade, if the player came to the front / left during the swipe
		attkList.push_back({
			.name = "headBladeTailFollow", .action = "Attk3", .priority = 1, .cooldownSec = 0.f,
			.minRange = 2.f, .maxRange = 7.f, .sectors = sectorFront | sectorLeft, .phases = ToPhaseBit(2),
			.trackSpeedDeg = 90.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.4f, .hitboxGroup = "headBlade",
			.followUps = {"breathFanFollow"}, .isOpener = false
		});

		// third hit after either head blade follow-up
		attkList.push_back({
			.name = "breathFanFollow", .action = "Attk4", .priority = 1, .cooldownSec = 0.f,
			.minRange = 4.f, .maxRange = 8.f, .sectors = sectorFront, .phases = ToPhaseBit(2),
			.trackSpeedDeg = 30.f, .recoverSec = 0.2f, .whiffRecoverSec = 0.4f, .hitboxGroup = "breath",
			.isOpener = false
		});

		return attkList;
	}();

	return attacks;
}
