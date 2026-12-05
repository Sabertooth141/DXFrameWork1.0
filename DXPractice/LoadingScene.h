#pragma once
#include <cstdint>
#include <DirectXMath.h>
#include <string>
#include <unordered_set>
#include <vector>

#include "Scene.h"

struct PreloadEntry;

class LoadingScene : public Scene
{
public:
	using Scene::Scene;

	void OnEnter() override;
	void OnUpdate(float deltaTime) override;
	void OnDrawUI(TextRenderer& text, UIRenderer& ui) override;

private:
	enum class LoadJobKind : uint8_t
	{
		MODEL,
		TEXTURE,
		CLIP
	};

	struct LoadJob
	{
		LoadJobKind kind = LoadJobKind::MODEL;
		std::string path;           // MODEL / CLIP: the exact string the caches key on
		std::wstring texturePath;   // TEXTURE
		std::string modelPath;      // CLIP: the model whose skeleton the clip is built for
		int groupIndex = -1;        // log line this job counts towards
		int textureGroupIndex = -1; // MODEL: where its mesh textures are counted
	};

	// one log line per group: "Motion Data: Dragon  23/45" -> "Complete"
	struct LoadGroup
	{
		std::string label;
		int doneCount = 0;
		int totalCount = 0;
		bool isOpened = false; // line added (when its first job ran)
	};

	struct LogLine
	{
		std::string text;
		DirectX::XMFLOAT4 color{};
		int groupIndex = -1; // -1 = plain line, no status
		float typedChars = 0.f;

		bool IsTyped() const
		{
			return typedChars >= static_cast<float>(text.size());
		}
	};

	// queue
	void QueueEntry(const PreloadEntry& entry);
	void QueueClips(const PreloadEntry& entry, const std::string& modelPath, int groupIndex);
	int AddGroup(std::string label);
	void AddJob(LoadJob job);
	bool AcceptTexture(const std::wstring& path);

	// run
	void RunJobs();
	void RunJob(const LoadJob& job);

	// log
	void AddLine(std::string text, DirectX::XMFLOAT4 color, int groupIndex = -1);
	void OpenGroup(int groupIndex);
	void UpdateTyping(float deltaTime);
	bool AreAllLinesTyped() const;
	std::string GetGroupStatus(const LoadGroup& group) const;

	// draw
	void DrawHeader(TextRenderer& text) const;
	void DrawLog(TextRenderer& text, UIRenderer& ui) const;
	void DrawSpinner(UIRenderer& ui) const;
	void DrawLogo(UIRenderer& ui) const;

private:
	std::vector<LoadJob> jobs;
	std::vector<LoadGroup> groups;
	std::unordered_set<std::wstring> queuedTextures; // a texture shared by meshes counts once
	size_t nextJobIndex = 0;

	std::vector<LogLine> lines;
	size_t typingLineIndex = 0; // first line not fully typed
	size_t introLineCount = 0;  // header shows BOOTING SYSTEM until these are typed
	bool hasQueuedOutro = false;
	float readyTimer = 0.f;     // all typed and loaded: hold the last line before the fade

	std::string targetScene;
	float timeSec = 0.f;

	ID3D11ShaderResourceView* logoImg = nullptr;


#ifndef NDEBUG
	float loadSec = 0.f;
#endif
};