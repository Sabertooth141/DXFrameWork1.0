#include "LoadingScene.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <string_view>

#include "AnimationClipCache.h"
#include "AnimSetFile.h"
#include "CharacterData.h"
#include "ModelCache.h"
#include "ModelReader.h"
#include "PrefabRegistry.h"
#include "PreloadData.h"
#include "SceneManager.h"
#include "TextRenderer.h"
#include "TextureCache.h"
#include "UIRenderer.h"
#include "UIStyle.h"
#include "Win.h"

namespace
{
	const std::wstring logoImagePath = L"../../assets/ui/projectLogo.png";
	constexpr auto defaultTargetScene = "Game";

	// per-frame work: keep loading until this much time has passed, then draw a frame
	constexpr std::chrono::milliseconds jobBudget{25};

	constexpr float exitSec = 0.3f;
	constexpr float enterSec = 0.8f; // fade into the target scene
	constexpr float readyHoldSec = 0.6f; // last line stays readable before the fade

	// log text (ascii only: the typewriter cuts by byte)
	constexpr std::array<std::string_view, 2> introLines = {
		"Commencing System Check",
		"Memory Unit: Stable"
	};
	constexpr std::array<std::string_view, 2> outroLines = {
		"All Systems Green",
		"Launching Combat Simulation"
	};
	constexpr std::array<std::string_view, 5> memoLines = {
		"Memo: [Left Click] Combo 1  /  [Right Click] Combo 2",
		"Memo: [Space] Evade - no damage during the roll",
		"Memo: [Shift] Sprint",
		"Memo: [Q] Turn the camera to the dragon",
		"Memo: Watch the dragon's wind-up before it strikes"
	};
	int loadCount = 0; // which memo to show: lives as long as the program, so each load shows the next one

	// typing
	constexpr float typeCharsPerSec = 90.f; // x (1 + lines waiting): a backlog catches up quickly
	constexpr float cursorBlinkHz = 2.f;
	constexpr float cursorWidth = 10.f;
	constexpr float cursorHeight = 20.f;
	constexpr float cursorGap = 4.f;

	// layout (1920x1080)
	constexpr float headerX = 60.f;
	constexpr float headerBaselineY = 90.f;
	constexpr float subtitleGap = 12.f;
	constexpr float logX = 80.f;
	constexpr float logTopY = 140.f;
	constexpr float logLineStep = 34.f;
	constexpr size_t maxVisibleLines = 24;
	constexpr float statusGap = 20.f;

	// placeholder spinner (until an image): a ring of squares with a rotating highlight
	constexpr DirectX::XMFLOAT2 spinnerCenter{1840.f, 70.f};
	constexpr int spinnerDotCount = 8;
	constexpr float spinnerRadius = 16.f;
	constexpr float spinnerDotSize = 6.f;
	constexpr float spinnerRevPerSec = 1.f;
	constexpr float spinnerMinAlpha = 0.15f;
}

void LoadingScene::OnEnter()
{
	Scene::OnEnter();

	targetScene = context.globalContext.loadingTargetScene;
	if (targetScene.empty() || !context.sceneManager->IsRegistered(targetScene))
	{
#ifndef NDEBUG
		context.textRenderer.Log("[Loading] target '%s' not registered, loading '%s'", targetScene.c_str(),
		                         defaultTargetScene);
#endif
		targetScene = defaultTargetScene;
	}

	logoImg = TextureCache::Load(context.renderer, logoImagePath);

	for (const std::string_view line : introLines)
	{
		AddLine(std::string(line), UIStyle::text);
	}
	introLineCount = lines.size();

	AddLine(std::string(memoLines[static_cast<size_t>(loadCount) % memoLines.size()]), UIStyle::dimText);
	loadCount++;

	for (const PreloadEntry& entry : GamePreloadList())
	{
		QueueEntry(entry);
	}
}

void LoadingScene::OnUpdate(float deltaTime)
{
	Scene::OnUpdate(deltaTime);

	timeSec += deltaTime;
	UpdateTyping(deltaTime);

	// wait for our own fade-in (a long job would freeze it)
	if (context.sceneManager->IsTransitioning())
	{
		return;
	}

	RunJobs();

	if (nextJobIndex < jobs.size())
	{
		return;
	}

	if (!hasQueuedOutro)
	{
		hasQueuedOutro = true;
		for (const std::string_view line : outroLines)
		{
			AddLine(std::string(line), UIStyle::text);
		}

#ifndef NDEBUG
		context.textRenderer.Log("[Loading] %zu jobs in %.1f s -> %s", jobs.size(), loadSec, targetScene.c_str());
#endif
	}

	if (!AreAllLinesTyped())
	{
		return;
	}

	readyTimer += deltaTime;
	if (readyTimer >= readyHoldSec)
	{
		context.sceneManager->RequestChange(targetScene, exitSec, enterSec);
	}
}

// ---------------------------------------------------------------- queue

void LoadingScene::QueueEntry(const PreloadEntry& entry)
{
	const PrefabDef* prefab = PrefabRegistry::Instance().Find(entry.prefabName);
	assert(prefab && "PreloadData: prefab name not registered");
	if (!prefab)
	{
		return;
	}

	assert(prefab->shape == PrefabShape::MODEL && "PreloadData: only model prefabs need preloading");

	const int modelGroup = AddGroup("Model Data: " + entry.displayName);
	const int textureGroup = AddGroup("Texture Data: " + entry.displayName);
	const int motionGroup = AddGroup("Motion Data: " + entry.displayName);

	// model first: clip jobs need its skeleton, and it inserts its mesh textures right after itself
	AddJob({
		.kind = LoadJobKind::MODEL, .path = prefab->modelPath, .groupIndex = modelGroup,
		.textureGroupIndex = textureGroup
	});

	for (const std::wstring& texturePath : entry.extraTextures)
	{
		if (AcceptTexture(texturePath))
		{
			AddJob({.kind = LoadJobKind::TEXTURE, .texturePath = texturePath, .groupIndex = textureGroup});
		}
	}

	if (entry.character)
	{
		QueueClips(entry, prefab->modelPath, motionGroup);
	}
}

void LoadingScene::QueueClips(const PreloadEntry& entry, const std::string& modelPath, int groupIndex)
{
	// same source as AnimSetComponent::LoadFile: the json wins, the code tables are the fallback
	const CharacterData& character = *entry.character;

	AnimSetDesc desc;
	if (!AnimSetFile::Load(character.animSetPath, desc).ok)
	{
		desc = {};
		desc.animDir = character.animDir;
		for (const ClipDef& clip : character.clips)
		{
			desc.clips.push_back({clip.name, clip.loop});
		}
	}

	for (const AnimClipDesc& clip : desc.clips)
	{
		// same path string as AnimSetComponent::RegisterClips, so the cache sees one key per file
		std::string path = desc.animDir + clip.name + ".fbx";

		std::error_code errCode;
		if (!std::filesystem::exists(path, errCode))
		{
			OutputDebugStringA(("[Loading] clip file not found, skipped: " + path + "\n").c_str());
			continue;
		}

		AddJob({.kind = LoadJobKind::CLIP, .path = std::move(path), .modelPath = modelPath, .groupIndex = groupIndex});
	}
}

int LoadingScene::AddGroup(std::string label)
{
	groups.push_back({.label = std::move(label)});
	return static_cast<int>(groups.size()) - 1;
}

void LoadingScene::AddJob(LoadJob job)
{
	groups[job.groupIndex].totalCount++;
	jobs.push_back(std::move(job));
}

bool LoadingScene::AcceptTexture(const std::wstring& path)
{
	if (path.empty() || queuedTextures.contains(path))
	{
		return false;
	}

	std::error_code errCode;
	if (!std::filesystem::exists(path, errCode))
	{
		OutputDebugStringW((L"[Loading] texture not found, skipped: " + path + L"\n").c_str());
		return false;
	}

	queuedTextures.insert(path);
	return true;
}

// ---------------------------------------------------------------- run

void LoadingScene::RunJobs()
{
	using Clock = std::chrono::steady_clock;
	const Clock::time_point startedAt = Clock::now();

	while (nextJobIndex < jobs.size())
	{
		// copy: a model job inserts into jobs, which can reallocate it under a reference
		const LoadJob job = jobs[nextJobIndex];
		OpenGroup(job.groupIndex);
		RunJob(job);
		groups[job.groupIndex].doneCount++;
		nextJobIndex++;

		if (Clock::now() - startedAt >= jobBudget)
		{
			break;
		}
	}

#ifndef NDEBUG
	loadSec += std::chrono::duration<float>(Clock::now() - startedAt).count();
#endif
}

void LoadingScene::RunJob(const LoadJob& job)
{
	switch (job.kind)
	{
	case LoadJobKind::MODEL:
		{
			const ModelReader& model = ModelCache::LoadModel(context.renderer, job.path);

			// mesh textures are only known once the model is read: same path + mips as GameObject's LoadAlbedo
			std::vector<LoadJob> textureJobs;
			const auto queueTexture = [&](const std::wstring& path)
			{
				if (AcceptTexture(path))
				{
					textureJobs.push_back({
						.kind = LoadJobKind::TEXTURE, .texturePath = path, .groupIndex = job.textureGroupIndex
					});
				}
			};

			if (model.HasSkeleton())
			{
				for (const auto& mesh : model.GetSkinnedMeshes())
				{
					queueTexture(mesh.material.albedoPath);
				}
			}
			else
			{
				for (const auto& mesh : model.GetMeshes())
				{
					queueTexture(mesh.material.albedoPath);
				}
			}

			// right after this model job (still at nextJobIndex), so its texture line finishes before the next line
			groups[job.textureGroupIndex].totalCount += static_cast<int>(textureJobs.size());
			jobs.insert(jobs.begin() + static_cast<std::ptrdiff_t>(nextJobIndex + 1), textureJobs.begin(),
			            textureJobs.end());
			break;
		}
	case LoadJobKind::TEXTURE:
		TextureCache::Load(context.renderer, job.texturePath, true);
		break;
	case LoadJobKind::CLIP:
		{
			// cache hit: the model job for this entry ran before any of its clips
			const ModelReader& model = ModelCache::LoadModel(context.renderer, job.modelPath);
			assert(model.HasSkeleton() && "PreloadData: character data on a model without a skeleton");
			if (model.HasSkeleton())
			{
				AnimationClipCache::LoadClip(job.path, *model.GetSkeleton());
			}
			break;
		}
	default:
		assert(false && "LoadingScene::RunJob: unhandled job kind");
		break;
	}
}

// ---------------------------------------------------------------- log

void LoadingScene::AddLine(std::string text, DirectX::XMFLOAT4 color, int groupIndex)
{
	lines.push_back({.text = std::move(text), .color = color, .groupIndex = groupIndex});
}

void LoadingScene::OpenGroup(int groupIndex)
{
	LoadGroup& group = groups[groupIndex];
	if (group.isOpened)
	{
		return;
	}

	group.isOpened = true;
	AddLine(group.label, UIStyle::text, groupIndex);
}

void LoadingScene::UpdateTyping(float deltaTime)
{
	if (typingLineIndex >= lines.size())
	{
		return;
	}

	const size_t waitingLines = lines.size() - typingLineIndex - 1;
	const float speed = typeCharsPerSec * (1.f + static_cast<float>(waitingLines));

	LogLine& line = lines[typingLineIndex];
	line.typedChars += speed * deltaTime;
	if (line.IsTyped())
	{
		typingLineIndex++;
	}
}

bool LoadingScene::AreAllLinesTyped() const
{
	return typingLineIndex >= lines.size();
}

std::string LoadingScene::GetGroupStatus(const LoadGroup& group) const
{
	if (group.doneCount >= group.totalCount)
	{
		return "Complete";
	}

	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%d/%d", group.doneCount, group.totalCount);
	return buffer;
}

// ---------------------------------------------------------------- draw

void LoadingScene::OnDrawUI(TextRenderer& text, UIRenderer& ui)
{
	Scene::OnDrawUI(text, ui);

	ui.DrawRect({0.f, 0.f}, {UIStyle::screenWidth, UIStyle::screenHeight}, UIStyle::backGround);

	DrawLogo(ui);
	DrawHeader(text);
	DrawLog(text, ui);
	DrawSpinner(ui);
}

void LoadingScene::DrawHeader(TextRenderer& text) const
{
	constexpr std::string_view title = "LOADING";

	std::string_view phase = "SYSTEM READY";
	if (typingLineIndex < introLineCount)
	{
		phase = "BOOTING SYSTEM";
	}
	else if (nextJobIndex < jobs.size())
	{
		phase = "LOADING DATA";
	}

	// two sizes on one baseline
	const float titleTop = headerBaselineY - text.GetBaselineOffset(UIStyle::headingScale);
	text.DrawScreen(title, {headerX, titleTop}, UIStyle::text, UIStyle::headingScale);

	const float subtitleX = headerX + text.Measure(title, UIStyle::headingScale).x + subtitleGap;
	const float subtitleTop = headerBaselineY - text.GetBaselineOffset(UIStyle::smallScale);
	text.DrawScreen("- " + std::string(phase), {subtitleX, subtitleTop}, UIStyle::text, UIStyle::smallScale);
}

void LoadingScene::DrawLog(TextRenderer& text, UIRenderer& ui) const
{
	const size_t firstVisible = lines.size() > maxVisibleLines ? lines.size() - maxVisibleLines : 0;
	const float capCenterOffset = text.GetCapCenterOffset(UIStyle::smallScale);

	// cursor: end of the line being typed, or an empty prompt line below the log when waiting
	DirectX::XMFLOAT2 cursorPos{logX, logTopY + static_cast<float>(lines.size() - firstVisible) * logLineStep};

	for (size_t i = firstVisible; i < lines.size(); i++)
	{
		const LogLine& line = lines[i];
		const float top = logTopY + static_cast<float>(i - firstVisible) * logLineStep;

		const size_t typedCount = (std::min)(static_cast<size_t>(line.typedChars), line.text.size());
		const std::string_view shown = std::string_view(line.text).substr(0, typedCount);
		text.DrawScreen(shown, {logX, top}, line.color, UIStyle::smallScale);

		if (!line.IsTyped())
		{
			if (i == typingLineIndex)
			{
				cursorPos = {logX + text.Measure(shown, UIStyle::smallScale).x + cursorGap, top};
			}
			continue;
		}

		if (line.groupIndex >= 0)
		{
			const float statusX = logX + text.Measure(line.text, UIStyle::smallScale).x + statusGap;
			text.DrawScreen(GetGroupStatus(groups[line.groupIndex]), {statusX, top}, UIStyle::HUD,
			                UIStyle::smallScale);
		}
	}

	const bool isCursorOn = std::fmod(timeSec * cursorBlinkHz, 1.f) < 0.5f;
	if (isCursorOn)
	{
		const float cursorTop = cursorPos.y + capCenterOffset - cursorHeight * 0.5f;
		ui.DrawRect({cursorPos.x, cursorTop}, {cursorWidth, cursorHeight}, UIStyle::text);
	}
}

void LoadingScene::DrawSpinner(UIRenderer& ui) const
{
	// the highlight walks around the ring; dots behind it fade out
	const float head = std::fmod(timeSec * spinnerRevPerSec, 1.f) * static_cast<float>(spinnerDotCount);

	for (int i = 0; i < spinnerDotCount; i++)
	{
		const float angle = DirectX::XM_2PI * static_cast<float>(i) / static_cast<float>(spinnerDotCount);
		const float x = spinnerCenter.x + std::cos(angle) * spinnerRadius - spinnerDotSize * 0.5f;
		const float y = spinnerCenter.y + std::sin(angle) * spinnerRadius - spinnerDotSize * 0.5f;

		float behind = head - static_cast<float>(i);
		if (behind < 0.f)
		{
			behind += static_cast<float>(spinnerDotCount);
		}

		DirectX::XMFLOAT4 color = UIStyle::text;
		color.w = (std::max)(spinnerMinAlpha, 1.f - behind / static_cast<float>(spinnerDotCount));
		ui.DrawRect({x, y}, {spinnerDotSize, spinnerDotSize}, color);
	}
}

void LoadingScene::DrawLogo(UIRenderer& ui) const
{
	if (!logoImg)
	{
		return;
	}

	const float imgScale = 0.5f;
	DirectX::XMFLOAT2 imgSize = {ui.GetImageSize(logoImg).x * imgScale, ui.GetImageSize(logoImg).y * imgScale};
	DirectX::XMFLOAT2 imgPosition = {(WIN_WIDTH - imgSize.x) * 0.5f, (WIN_HEIGHT - imgSize.y) * 0.5f};

	ui.DrawImage(logoImg, imgPosition, imgSize, {1.f, 1.f, 1.f, 0.5f});
}
