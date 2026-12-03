#include "Scene.h"
#include "PrefabRegistry.h"
#include "SpriteVertex.h"
#include "App.h"
#include "ModelCache.h"
#include "ModelReader.h"

GameObject* Scene::Instantiate(const std::string& prefab, const DirectX::XMFLOAT3& pos)
{
	if (isClearing)
	{
		return nullptr;
	}

	const PrefabDef* prefabDef = PrefabRegistry::Instance().Find(prefab);
	if (!prefabDef)
	{
		assert(false && "Scene::Instantiate: unknown prefab");
		return nullptr;
	}

	std::unique_ptr<GameObject> object = CreateObjectShell(*PrefabRegistry::Instance().Find(prefab));

	object->SetName(prefab);
	object->SetPrefabName(prefab);

	object->GetTransform()->SetPosition(pos);
	prefabDef->setupFunction(*object);

	GameObject* raw = object.get();
	pendingSpawn.push_back(std::move(object));
	return raw;
}

GameObject* Scene::Add2DObject()
{
	if (isClearing)
	{
		return nullptr;
	}

	MeshData quad = MakeSpriteQuad();
	auto object = std::make_unique<GameObject>(quad.vertices, quad.indices, context);
	objects.push_back(std::move(object));

	return objects.back().get();
}

GameObject* Scene::Add3DObject(const std::string& modelPath, const MaterialData& matData)
{
	if (isClearing)
	{
		return nullptr;
	}

	const ModelReader& model = ModelCache::LoadModel(context.renderer, modelPath);
	auto object = std::make_unique<GameObject>(matData, model, context);

	objects.push_back(std::move(object));
	return objects.back().get();
}

GameObject* Scene::AddEmptyObject()
{
	auto object = std::make_unique<GameObject>(context);

	objects.push_back(std::move(object));
	return objects.back().get();
}

std::unique_ptr<GameObject> Scene::CreateObjectShell(const PrefabDef& def)
{
	switch (def.shape)
	{
	case PrefabShape::MODEL:
		{
			const ModelReader& model = ModelCache::LoadModel(context.renderer, def.modelPath);
			return std::make_unique<GameObject>(def.matData, model, context, L"VertexShader.cso", def.psPath);
		}
	case PrefabShape::EMPTY:
		return std::make_unique<GameObject>(context);
	case PrefabShape::SPRITE:
	default:
		{
			const MeshData meshQuad = MakeSpriteQuad();
			return std::make_unique<GameObject>(meshQuad.vertices, meshQuad.indices, context);
		}
	}
}

void Scene::Destroy(GameObject* object)
{
	if (!object)
	{
		return;
	}

	if (std::ranges::find(pendingDestroy, object) != pendingDestroy.end())
	{
		return;
	}

	pendingDestroy.push_back(object);
}

void Scene::Update(float deltaTime)
{
	for (auto& object : objects)
		object->Update(deltaTime);
}

GameObject* Scene::InstantiateAsLayout(const std::string& prefab, const DirectX::XMFLOAT3& pos)
{
	GameObject* object = Instantiate(prefab, pos);
	if (object) object->SetLayoutObject(true);
	return object;
}

void Scene::Clear()
{
	isClearing = true;

	for (auto& obj : objects)
	{
		UnregisterFromSys(obj.get());
	}
	for (auto& obj : pendingSpawn)
	{
		UnregisterFromSys(obj.get());
	}

	objects.clear();
	pendingSpawn.clear();
	pendingDestroy.clear();
	isClearing = false;
}

void Scene::FlushPending()
{
	for (GameObject* object : pendingDestroy) UnregisterFromSys(object);

	std::erase_if(objects, [this](const std::unique_ptr<GameObject>& p)
	{
		return std::ranges::find(pendingDestroy, p.get()) != pendingDestroy.end();
	});

	// object spawned and destroyed in the same frame (this was a leak/crash before)
	std::erase_if(pendingSpawn, [this](const std::unique_ptr<GameObject>& p)
	{
		return std::ranges::find(pendingDestroy, p.get()) != pendingDestroy.end();
	});
	pendingDestroy.clear();

	for (auto& object : pendingSpawn) objects.push_back(std::move(object));
	pendingSpawn.clear();
}

bool Scene::IsPendingDestroy(const GameObject* obj) const
{
	return std::ranges::find(pendingDestroy, obj) != pendingDestroy.end();
}

void Scene::UnregisterFromSys(GameObject* object)
{
	context.physicsSys.Unregister(object);
	context.hitDetectionSys.Unregister(object);
	context.scriptSys.Unregister(object);
	context.animationSys.Unregister(object);
	context.skeletalAnimationSys.Unregister(object);
	context.springBoneSys.Unregister(object);
	context.renderSys.Unregister(object);
	context.audioSys.Unregister(object);
}
