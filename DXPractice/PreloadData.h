#pragma once
#include <string>
#include <vector>

struct CharacterData;

struct PreloadEntry
{
	std::string prefabName;                    // model path comes from PrefabRegistry
	std::string displayName;                   // shown in the loading log
	const CharacterData* character = nullptr;  // animset path + fallback clips; null = model only
	std::vector<std::wstring> extraTextures;   // set in code by the prefab (SetMaterialTexture), not in the FBX
};

const std::vector<PreloadEntry>& GamePreloadList();

