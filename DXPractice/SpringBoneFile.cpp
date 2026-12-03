#include "SpringBoneFile.h"

#include <fstream>

#include "nlohmann/json.hpp"
#include "SpringBoneComponent.h"

namespace
{
	constexpr int fileVersion = 1;
	constexpr int maxIterations = 8;

	bool JsonToFloat3(const nlohmann::ordered_json& json, DirectX::XMFLOAT3& out)
	{
		if (!json.is_array() || json.size() != 3)
		{
			return false;
		}
		for (const auto& element : json)
		{
			if (!element.is_number())
			{
				return false;
			}
		}
		out = {json[0].get<float>(), json[1].get<float>(), json[2].get<float>()};
		return true;
	}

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

	// 3 decimals = 1 mm
	double Round3(float v)
	{
		return std::round(static_cast<double>(v) * 1000.0) / 1000.0;
	}

	nlohmann::ordered_json RangeToJson(const SpringRange& range)
	{
		return nlohmann::ordered_json::array({ Round3(range.root), Round3(range.tip) });
	}

	nlohmann::ordered_json Float3ToJson(const DirectX::XMFLOAT3& v)
	{
		return nlohmann::ordered_json::array({ Round3(v.x), Round3(v.y), Round3(v.z) });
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
			ReadRange(entry, "stiffness", 0.f, 20.f, label, group.stiffness, result.warnings);
			ReadRange(entry, "drag", 0.f, 1.f, label, group.drag, result.warnings);
			ReadRange(entry, "gravity", -10.f, 10.f, label, group.gravity, result.warnings);
			ReadRange(entry, "radius", 0.f, 0.5f, label, group.radius, result.warnings);
			ReadRange(entry, "inertia", 0.f, 1.f, label, group.inertia, result.warnings);
			ReadRange(entry, "maxAngle", 0.f, 180.f, label, group.maxAngle, result.warnings);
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

	if (const auto it = root.find("colliders"); it != root.end() && it->is_array())
	{
		for (size_t i = 0; i < it->size(); i++)
		{
			const auto& entry = (*it)[i];
			SpringColliderDesc collider;
			if (entry.is_object())
			{
				collider.boneName = GetString(entry, "bone");
				collider.name = GetString(entry, "name");
			}

			if (collider.boneName.empty())
			{
				result.warnings.push_back("colliders[" + std::to_string(i) + "]：bone がありません（スキップ）");
				continue;
			}

			if (collider.name.empty())
			{
				collider.name = collider.boneName;
			}

			const std::string label = "collider " + collider.name;
			if (const auto a = entry.find("a"); a != entry.end() && !JsonToFloat3(*a, collider.localCenterA))
			{
				result.warnings.push_back(label + ".a：[x, y, z] の数値ではありません（0 を使用）");
			}
			if (const auto b = entry.find("b"); b != entry.end() && !JsonToFloat3(*b, collider.localCenterB))
			{
				result.warnings.push_back(label + ".b：[x, y, z] の数値ではありません（0 を使用）");
			}

			if (const auto radius = entry.find("radius"); radius != entry.end())
			{
				if (radius->is_number() && radius->get<float>() > 0.f && radius->get<float>() <= 0.5f)
				{
					collider.radius = radius->get<float>();
				}
				else
				{
					result.warnings.push_back(label + ".radius：0〜0.5 の数値ではありません（既定値を使用）");
				}
			}

			if (const auto groupNames = entry.find("groups"); groupNames != entry.end() && groupNames->is_array())
			{
				for (const auto& groupName : *groupNames)
				{
					if (groupName.is_string())
					{
						collider.groupNames.push_back(groupName.get<std::string>());
					}
					else
					{
						result.warnings.push_back(label + ".groups：文字列でない項目をスキップ");
					}
				}
			}

			desc.colliderDescs.push_back(std::move(collider));
		}
	}

	out = std::move(desc);
	result.ok = true;
	result.message = "読み込み：グループ " + std::to_string(out.groupDescs.size()) + " 個、チェーン "
		+ std::to_string(out.chainDescs.size()) + " 個、コライダー " + std::to_string(out.colliderDescs.size()) + " 個";
	if (!result.warnings.empty())
	{
		result.message += "（警告 " + std::to_string(result.warnings.size()) + " 件）";
	}
	return result;
}

SpringBoneFile::Result SpringBoneFile::Save(const std::string& path, const SpringBoneDesc& desc)
{
	Result result;

	nlohmann::ordered_json groups = nlohmann::ordered_json::array();
	for (const SpringGroupDesc& group : desc.groupDescs)
	{
		nlohmann::ordered_json entry;
		entry["name"] = group.name;
		entry["stiffness"] = RangeToJson(group.stiffness);
		entry["drag"] = RangeToJson(group.drag);
		entry["gravity"] = RangeToJson(group.gravity);
		entry["radius"] = RangeToJson(group.radius);
		entry["inertia"] = RangeToJson(group.inertia);
		entry["maxAngle"] = RangeToJson(group.maxAngle);
		groups.push_back(std::move(entry));
	}

	nlohmann::ordered_json chains = nlohmann::ordered_json::array();
	for (const SpringChainDesc& chain : desc.chainDescs)
	{
		nlohmann::ordered_json entry;
		entry["root"] = chain.rootBone;
		entry["group"] = chain.groupName;
		if (chain.tailLen > 0.f)
		{
			entry["tail"] = Round3(chain.tailLen); // 0 = the leaf's own length, not written
		}
		chains.push_back(std::move(entry));
	}

	nlohmann::ordered_json colliders = nlohmann::ordered_json::array();
	for (const SpringColliderDesc& collider : desc.colliderDescs)
	{
		nlohmann::ordered_json entry;
		entry["name"] = collider.name;
		entry["bone"] = collider.boneName;
		entry["a"] = Float3ToJson(collider.localCenterA);
		entry["b"] = Float3ToJson(collider.localCenterB);
		entry["radius"] = Round3(collider.radius);
		if (!collider.groupNames.empty())
		{
			entry["groups"] = collider.groupNames; // none = every group, not written
		}
		colliders.push_back(std::move(entry));
	}

	// one entry per line: readable, and a changed value is a one-line git diff
	const auto writeArray = [](std::string& text, const nlohmann::ordered_json& array)
		{
			text += "[\n";
			for (size_t i = 0; i < array.size(); i++)
			{
				text += "  " + array[i].dump();
				text += i + 1 < array.size() ? ",\n" : "\n";
			}
			text += " ]";
		};

	std::string text = "{\n";
	text += " \"version\": " + std::to_string(fileVersion) + ",\n";
	text += " \"iterations\": " + std::to_string(desc.iterations) + ",\n";
	text += " \"groups\": ";
	writeArray(text, groups);
	text += ",\n \"chains\": ";
	writeArray(text, chains);
	text += ",\n \"colliders\": ";
	writeArray(text, colliders);
	text += "\n}\n";

	// write to .tmp then rename, so a failed write never leaves a half file (same as HitVolumeFile)
	const std::filesystem::path filePath = path;
	std::error_code errCode;
	std::filesystem::create_directories(filePath.parent_path(), errCode);

	std::filesystem::path tempPath = filePath;
	tempPath += ".tmp";
	{
		std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
		if (!out)
		{
			result.message = "保存失敗：" + path + " を開けません";
			return result;
		}
		out << text;
		if (!out)
		{
			result.message = "保存失敗：書き込みエラー";
			return result;
		}
	}
	std::filesystem::rename(tempPath, filePath, errCode);
	if (errCode)
	{
		std::filesystem::remove(tempPath, errCode);
		result.message = "保存失敗：" + path + " を置き換えられません";
		return result;
	}

	result.ok = true;
	result.fileFound = true;
	result.message = "保存しました：チェーン " + std::to_string(desc.chainDescs.size()) + " 本、コライダー "
		+ std::to_string(desc.colliderDescs.size()) + " 個 → " + path;
	return result;
}
