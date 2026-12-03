#include "PreloadData.h"

#include "CharacterData.h"

const std::vector<PreloadEntry>& GamePreloadList()
{
	static const std::vector<PreloadEntry> list = []()
	{
		std::vector<PreloadEntry> entries;

		// keep extraTextures in sync with the dragon prefab
		entries.push_back({
			"dragon", "Dragon", &DragonData(),
			{
				L"../../assets/models/scifiDragon/Textures/T_SciFi_Dragon_4Wings_Armor_BaseColor_Skin1.tga",
				L"../../assets/models/scifiDragon/Textures/T_SciFi_Dragon_4Wings_Body_BaseColor_Skin1.tga"
			}
		});

		entries.push_back({"player", "Player", &PlayerData(), {}});;

		return entries;
	}();

	return list;
}
