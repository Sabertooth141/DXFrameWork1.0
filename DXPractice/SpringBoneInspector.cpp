#include "SpringBoneInspector.h"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <vector>

#include "EditorUtils.h"
#include "GameObject.h"
#include "SkeletalAnimatorComponent.h"
#include "SpringBoneComponent.h"

using EditorUtils::ContainsNoCase;
using EditorUtils::InputString;

namespace
{
	constexpr ImGuiSliderFlags clampFlags = ImGuiSliderFlags_AlwaysClamp;
	const ImVec4 skippedColor{1.f, 0.4f, 1.f, 1.f}; // same purple as a hit volume with a missing bone

	// root / tip on one line: SpringRange is two floats in a row
	bool DragRange(const char* label, SpringRange& range, float speed, float minValue, float maxValue, const char* format)
	{
		return ImGui::DragFloat2(label, &range.root, speed, minValue, maxValue, format, clampFlags);
	}
}

void SpringBoneInspector::Draw(GameObject& object, SpringBoneComponent& springBones)
{
	if (currObject != &object)
	{
		currObject = &object;
		selectedCollider = -1;
		boneFilter[0] = '\0';
		message = springBones.GetLoadMessage();
		isMessageOk = true;
	}

	if (!ImGui::CollapsingHeader("SpringBone", ImGuiTreeNodeFlags_DefaultOpen))
	{
		springBones.highlightedCollider = -1;
		return;
	}
	// the inspector already has "名前" / "削除" widgets: separate ID scope so they do not collide
	ImGui::PushID("SpringBone");

	const SpringBoneDesc& desc = springBones.GetDesc();

	// file
	const std::string& path = springBones.GetDataPath();
	ImGui::TextDisabled("%s", path.empty() ? "（ファイルなし）" : path.c_str());
	ImGui::BeginDisabled(path.empty());
	if (ImGui::Button("保存"))
	{
		isMessageOk = springBones.SaveFile(message);
	}
	ImGui::SameLine();
	if (ImGui::Button("元に戻す"))
	{
		isMessageOk = springBones.ReloadFile(message);
		selectedCollider = -1;
	}
	ImGui::EndDisabled();
	ImGui::SameLine();
	if (ImGui::Button("リセット"))
	{
		springBones.ResetSim();
	}
	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("アニメーションの姿勢から垂らし直す（次の更新で）");
	}
	EditorUtils::StatusText(message, isMessageOk);

	// debug drawing
	ImGui::Checkbox("粒子", &springBones.isDrawingParticles);
	ImGui::SameLine();
	ImGui::Checkbox("静止形状", &springBones.isDrawingRest);
	ImGui::SameLine();
	ImGui::Checkbox("コライダー", &springBones.isDrawingColliders);
	ImGui::TextDisabled("F2 ですべて表示（選択中のコライダー = 白）");

	int iterations = desc.iterations;
	if (ImGui::SliderInt("反復回数", &iterations, 1, 8))
	{
		springBones.SetIterations(iterations);
	}

	// groups: root / tip pairs, applied live (no reset)
	if (ImGui::TreeNodeEx("グループ", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::TextDisabled("左 = 根元、右 = 先端");
		for (int g = 0; g < static_cast<int>(desc.groupDescs.size()); g++)
		{
			SpringGroupDesc group = desc.groupDescs[g];
			ImGui::PushID(g);
			ImGui::SeparatorText(group.name.c_str());

			bool isChanged = false;
			isChanged |= DragRange("剛性", group.stiffness, 0.05f, 0.f, 20.f, "%.2f");
			isChanged |= DragRange("抵抗", group.drag, 0.005f, 0.f, 1.f, "%.3f");
			isChanged |= DragRange("重力", group.gravity, 0.05f, -10.f, 10.f, "%.2f");
			isChanged |= DragRange("半径", group.radius, 0.002f, 0.f, 0.5f, "%.3f");
			isChanged |= DragRange("慣性", group.inertia, 0.01f, 0.f, 1.f, "%.2f");
			isChanged |= DragRange("最大角度", group.maxAngle, 0.5f, 0.f, 180.f, "%.0f°");
			if (isChanged)
			{
				springBones.SetGroup(g, group);
			}
			ImGui::PopID();
		}
		ImGui::TextDisabled("剛性：g 単位（1 = 1 節分曲がると重力と同じ力で戻る）");
		ImGui::TextDisabled("抵抗：1 ステップ（1/60 秒）で消える速度の割合");
		ImGui::TextDisabled("慣性：キャラの移動を受ける割合（1 = すべて、0 = 一緒に運ばれる）");
		ImGui::TreePop();
	}

	// chains: the virtual tail is the only per-chain value
	if (ImGui::TreeNode("チェーン（先端の長さ）"))
	{
		for (int c = 0; c < static_cast<int>(desc.chainDescs.size()); c++)
		{
			const SpringChainDesc& chainDesc = desc.chainDescs[c];
			ImGui::PushID(c);
			if (!springBones.IsChainLoaded(c))
			{
				ImGui::TextColored(skippedColor, "%s：スキップ（出力ログ参照）", chainDesc.rootBone.c_str());
			}
			else
			{
				float tailLen = chainDesc.tailLen;
				const char* format = tailLen > 0.f ? "%.3f m" : "既定";
				if (ImGui::DragFloat(chainDesc.rootBone.c_str(), &tailLen, 0.002f, 0.f, 1.f, format, clampFlags))
				{
					springBones.SetChainTail(c, tailLen);
				}
			}
			ImGui::PopID();
		}
		ImGui::TextDisabled("0 = 葉ボーン自身の長さ");
		ImGui::TreePop();
	}

	// colliders: edit a copy, push it back when anything changed (colliders only, the cloth keeps moving)
	ImGui::SeparatorText("コライダー");
	std::vector<SpringColliderDesc> colliderDescs = desc.colliderDescs;
	bool isCollidersChanged = false;

	const auto addCollider = [&](SpringColliderDesc collider)
	{
		colliderDescs.push_back(std::move(collider));
		selectedCollider = static_cast<int>(colliderDescs.size()) - 1;
		isCollidersChanged = true;
	};
	if (ImGui::Button("+ 球"))
	{
		addCollider({.name = "sphere", .boneName = "spine", .radius = 0.05f});
	}
	ImGui::SameLine();
	if (ImGui::Button("+ カプセル"))
	{
		addCollider({.name = "capsule", .boneName = "spine", .localCenterB = {0.f, 0.1f, 0.f}, .radius = 0.05f});
	}

	if (ImGui::BeginListBox("##colliders", {-FLT_MIN, 6.f * ImGui::GetTextLineHeightWithSpacing()}))
	{
		for (int i = 0; i < static_cast<int>(colliderDescs.size()); i++)
		{
			const SpringColliderDesc& collider = colliderDescs[i];
			const bool isSkipped = !springBones.IsColliderLoaded(i);

			char label[192];
			sprintf_s(label, "%s  (%s, r %.3f)", collider.name.c_str(), collider.boneName.c_str(), collider.radius);

			ImGui::PushID(i);
			if (isSkipped)
			{
				ImGui::PushStyleColor(ImGuiCol_Text, skippedColor);
			}
			if (ImGui::Selectable(label, i == selectedCollider))
			{
				selectedCollider = i == selectedCollider ? -1 : i;
			}
			if (isSkipped)
			{
				ImGui::PopStyleColor();
			}
			ImGui::PopID();
		}
		ImGui::EndListBox();
	}

	if (selectedCollider >= static_cast<int>(colliderDescs.size()))
	{
		selectedCollider = -1;
	}

	int removeIndex = -1;
	if (selectedCollider >= 0)
	{
		SpringColliderDesc& collider = colliderDescs[selectedCollider];
		ImGui::SeparatorText("選択中のコライダー");

		isCollidersChanged |= InputString("名前", collider.name);

		// bone: filterable list of every skeleton node
		const auto* animator = object.GetComponent<SkeletalAnimatorComponent>();
		if (ImGui::BeginCombo("ボーン", collider.boneName.c_str(), ImGuiComboFlags_HeightLarge))
		{
			if (ImGui::IsWindowAppearing())
			{
				ImGui::SetKeyboardFocusHere();
			}
			ImGui::InputTextWithHint("##boneFilter", "検索", boneFilter, sizeof(boneFilter));

			if (animator)
			{
				for (const SkeletonNode& node : animator->GetSkeleton().nodes)
				{
					if (!ContainsNoCase(node.name, boneFilter))
					{
						continue;
					}
					if (ImGui::Selectable(node.name.c_str(), node.name == collider.boneName))
					{
						collider.boneName = node.name;
						isCollidersChanged = true;
					}
				}
			}
			ImGui::EndCombo();
		}
		if (!springBones.IsColliderLoaded(selectedCollider))
		{
			ImGui::TextColored(skippedColor, "使われていません（出力ログ参照）");
		}

		// offsets: world metres along the bone's axes, same as hit volumes
		isCollidersChanged |= ImGui::DragFloat3("A", &collider.localCenterA.x, 0.005f, 0.f, 0.f, "%.3f");
		isCollidersChanged |= ImGui::DragFloat3("B", &collider.localCenterB.x, 0.005f, 0.f, 0.f, "%.3f");
		if (ImGui::SmallButton("B = A（球）"))
		{
			collider.localCenterB = collider.localCenterA;
			isCollidersChanged = true;
		}
		isCollidersChanged |= ImGui::DragFloat("半径", &collider.radius, 0.002f, 0.005f, 0.5f, "%.3f", clampFlags);

		// groups it pushes. The file's "none listed = all" is filled in on the first untick,
		// and the last one cannot be unticked (an empty list would mean "all" again)
		ImGui::TextUnformatted("押すグループ");
		for (const SpringGroupDesc& group : desc.groupDescs)
		{
			bool isListed = collider.groupNames.empty()
				|| std::find(collider.groupNames.begin(), collider.groupNames.end(), group.name) != collider.groupNames.end();
			if (!ImGui::Checkbox(group.name.c_str(), &isListed))
			{
				continue;
			}

			if (collider.groupNames.empty())
			{
				for (const SpringGroupDesc& other : desc.groupDescs)
				{
					collider.groupNames.push_back(other.name);
				}
			}

			if (isListed)
			{
				collider.groupNames.push_back(group.name);
			}
			else if (collider.groupNames.size() > 1)
			{
				std::erase(collider.groupNames, group.name);
			}
			isCollidersChanged = true;
		}

		if (ImGui::Button("複製"))
		{
			SpringColliderDesc copy = collider; // copy before push_back: it may reallocate
			addCollider(std::move(copy));
		}
		ImGui::SameLine();
		if (ImGui::Button("削除"))
		{
			removeIndex = selectedCollider;
		}
	}

	if (removeIndex >= 0)
	{
		colliderDescs.erase(colliderDescs.begin() + removeIndex);
		selectedCollider = -1;
		isCollidersChanged = true;
	}

	if (isCollidersChanged)
	{
		springBones.SetColliders(colliderDescs);
	}
	springBones.highlightedCollider = selectedCollider;

	ImGui::PopID();
}
