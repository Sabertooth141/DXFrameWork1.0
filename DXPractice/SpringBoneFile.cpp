#include "SpringBoneFile.h"

#include <fstream>

#include "nlohmann/json.hpp"
#include "SpringBoneComponent.h"

namespace
{
	constexpr int fileVersion = 1;
	constexpr int maxIterations = 8;

	std::string GetString(const nlohmann::ordered_json& obj, const char* key)
	{
		const auto it = obj.find(key);
		return it != obj.end() && it->is_string() ? it->get<std::string>() : std::string{};
	}

	// "key": [root, tip] or one number for both; missing = keep the default
	void ReadRange(const nlohmann::ordered_json& obj, const char* key, float minValue, float maxValue,
	               const std::string& label, SpringRange& inOut, std::vector<std::string>& warnings)
	{
		const auto it = obj.find(key);
		if (it == obj.end())
		{
			return;
		}

		SpringRange range;
		if (it->is_number())
		{
			range.root = it->get<float>();
			range.tip = range.root;
		}
		else if (it->is_array() && it->size() == 2 && (*it)[0].is_number() && (*it)[1].is_number())
		{
			range.root = (*it)[0].get<float>();
			range.tip = (*it)[1].get<float>();
		}
		else
		{
			warnings.push_back(label + "." + key + "：[root, tip] の数値ではありません（既定値を使用）");
			return;
		}

		const bool isInRange = range.root >= minValue && range.root <= maxValue
			&& range.tip >= minValue && range.tip <= maxValue;
		if (!isInRange)
		{
			warnings.push_back(label + "." + key + "：範囲外です（" + std::to_string(minValue) + "〜"
				+ std::to_string(maxValue) + "、既定値を使用）");
			return;
		}

		inOut = range;
	}
}

SpringBoneFile::Result SpringBoneFile::Load(const std::string& path, SpringBoneDesc& out)
{
	Result result;

	std::error_code errCode;
	if (!std::filesystem::exists(path, errCode))
	{
		result.message = "ファイルなし：" + path;
		return result;
	}
	result.fileFound = true;

	std::ifstream in(path, std::ios::binary);
	const nlohmann::ordered_json root = nlohmann::ordered_json::parse(in, nullptr, false, true);
	if (root.is_discarded() || !root.is_object())
	{
		result.message = "読み込み失敗：JSON の形式が不正です（" + path + "）";
		return result;
	}

	if (const auto it = root.find("version"); it != root.end() && it->is_number_integer()
		&& it->get<int>() > fileVersion)
	{
		result.message = "読み込み失敗：このエディタより新しい形式です（" + path + "）";
		return result;
	}

	SpringBoneDesc desc;

	if (const auto it = root.find("iterations"); it != root.end())
	{
		if (it->is_number_integer() && it->get<int>() >= 1 && it->get<int>() <= maxIterations)
		{
			desc.iterations = it->get<int>();
		}
		else
		{
			result.warnings.push_back("iterations：1〜" + std::to_string(maxIterations) + " の整数ではありません（"
				+ std::to_string(desc.iterations) + " を使用）");
		}
	}

	if (const auto it = root.find("groups"); it != root.end() && it->is_array())
	{
		for (size_t i = 0; i < it->size(); i++)
		{
			const auto& entry = (*it)[i];
			SpringGroupDesc group;
			group.name = entry.is_object() ? GetString(entry, "name") : std::string{};
			if (group.name.empty())
			{
				result.warnings.push_back("groups[" + std::to_string(i) + "]：name がありません（スキップ）");
				continue;
			}

			const bool isDuplicate = std::any_of(desc.groupDescs.begin(), desc.groupDescs.end(),
			                                     [&group](const SpringGroupDesc& other)
			                                     {
				                                     return other.name == group.name;
			                                     });
			if (isDuplicate)
			{
				result.warnings.push_back("group " + group.name + "：名前が重複しています（スキップ）");
				continue;
			}

			const std::string label = "group " + group.name;
			ReadRange(entry, "stiffness", 0.f, 1.f, label, group.stiffness, result.warnings);
			ReadRange(entry, "drag", 0.f, 1.f, label, group.drag, result.warnings);
			ReadRange(entry, "gravity", -10.f, 10.f, label, group.gravity, result.warnings);
			ReadRange(entry, "radius", 0.f, 0.5f, label, group.radius, result.warnings);
			ReadRange(entry, "inertia", 0.f, 1.f, label, group.inertia, result.warnings);
			desc.groupDescs.push_back(std::move(group));
		}
	}

	if (const auto it = root.find("chains"); it != root.end() && it->is_array())
	{
		for (size_t i = 0; i < it->size(); i++)
		{
			const auto& entry = (*it)[i];
			SpringChainDesc chain;
			if (entry.is_object())
			{
				chain.rootBone = GetString(entry, "root");
				chain.groupName = GetString(entry, "group");
			}

			if (chain.rootBone.empty())
			{
				result.warnings.push_back("chains[" + std::to_string(i) + "]：root がありません（スキップ）");
				continue;
			}

			if (const auto tail = entry.find("tail"); tail != entry.end())
			{
				if (tail->is_number() && tail->get<float>() >= 0.f && tail->get<float>() <= 1.f)
				{
					chain.tailLen = tail->get<float>();
				}
				else
				{
					result.warnings.push_back("chain " + chain.rootBone + ".tail：0〜1 の数値ではありません（既定の長さを使用）");
				}
			}

			desc.chainDescs.push_back(std::move(chain));
		}
	}

	out = std::move(desc);
	result.ok = true;
	result.message = "読み込み：グループ " + std::to_string(out.groupDescs.size()) + " 個、チェーン "
		+ std::to_string(out.chainDescs.size()) + " 個";
	if (!result.warnings.empty())
	{
		result.message += "（警告 " + std::to_string(result.warnings.size()) + " 件）";
	}
	return result;
}
