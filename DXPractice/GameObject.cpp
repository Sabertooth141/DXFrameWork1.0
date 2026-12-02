#include "GameObject.h"

#include "AnimationSystem.h"
#include "App.h"
#include "ModelReader.h"
#include "Material.h"
#include "SkeletalAnimatorComponent.h"
#include "TextureCache.h"

namespace
{
	// white 1x1 when the mesh has no texture
	ID3D11ShaderResourceView* LoadAlbedo(Renderer& renderer, const MeshMaterialInfo& material)
	{
		if (material.albedoPath.empty())
		{
			return TextureCache::LoadSolid(renderer);
		}
		return TextureCache::Load(renderer, material.albedoPath, true);
	}
}

GameObject::GameObject(const MaterialData& matData, const ModelReader& modelReader, GameContext& context,
                       const std::wstring& vsPath, const std::wstring& psPath) : GameObject(context)
{
	TransformComponent& transformComp = *GetTransform();

	if (modelReader.HasSkeleton())
	{
		AddComponent<MaterialComponent>(*renderer, matData, L"SkinnedVertexShader.cso", psPath, SkinnedVertex::GetInputLayout());
		for (auto& meshData : modelReader.GetSkinnedMeshes())
		{
			meshes.push_back(std::make_unique<MeshComponent>(*renderer, meshData, transformComp,
			                                                 LoadAlbedo(*renderer, meshData.material)));
			MergeLocalBounds(meshData.vertices);
		}

		AddComponent<SkeletalAnimatorComponent>(*renderer, modelReader.GetSkeleton());
	}
	else
	{
		AddComponent<MaterialComponent>(*renderer, matData, vsPath, psPath);
		for (auto& meshData : modelReader.GetMeshes())
		{
			meshes.push_back(std::make_unique<MeshComponent>(*renderer, meshData, transformComp,
			                                                 LoadAlbedo(*renderer, meshData.material)));
			MergeLocalBounds(meshData.vertices);
		}
	}

	AddComponent<MeshRendererComponent>();
}

GameObject::GameObject(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
                       GameContext& context,
                       const std::wstring& vsPath, const std::wstring& psPath) : GameObject(context)
{
	TransformComponent& transformComp = *GetTransform();
	AddComponent<MaterialComponent>(*renderer, MaterialData{}, vsPath, psPath);
	MeshData mesh = {vertices, indices};
	meshes.push_back(std::make_unique<MeshComponent>(*renderer, mesh, transformComp));
}

GameObject::GameObject(GameContext& context)
{
	this->context = &context;
	scriptSystem = &context.scriptSys;
	animationSystem = &context.animationSys;
	renderSystem = &context.renderSys;
	renderer = &context.renderer;
	physicsSystem = &context.physicsSys;
	TransformComponent& transformComp = AddComponent<TransformComponent>();
}

void GameObject::SetMaterialTexture(const std::string& materialName, const std::wstring& path)
{
	std::vector<MeshComponent*> targets;
	for (auto& mesh : meshes)
	{
		if (mesh->GetMaterialName() == materialName)
		{
			targets.push_back(mesh.get());
		}
	}

	assert(!targets.empty() && "SetMaterialTexture: no mesh uses this material (check the [ModelReader] log)");
	if (targets.empty())
	{
		return;
	}

	ID3D11ShaderResourceView* srv = TextureCache::Load(*renderer, path, true);
	for (MeshComponent* mesh : targets)
	{
		mesh->SetAlbedo(srv);
	}
}

void GameObject::Update(float deltaTime)
{
}

TransformComponent* GameObject::GetTransform()
{
	return GetComponent<TransformComponent>();
}

std::vector<std::unique_ptr<MeshComponent>>& GameObject::GetMeshes()
{
	return meshes;
}

bool GameObject::GetWorldBounds(DirectX::BoundingOrientedBox& out) const
{
	if (!hasLocalBounds)
	{
		return false;
	}

	DirectX::BoundingOrientedBox localBox;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(localBox, localBounds);
	localBox.Transform(out, DirectX::XMLoadFloat4x4(&boundsCorrection) * GetTransform()->GetMatrix());
	return true;
}

void GameObject::NotifyColliderEnter2D(const GameObject& other) const
{
	for (const auto& comp : components)
	{
		comp.second->OnCollisionEnter2D(other);
	}
}

void GameObject::NotifyColliderStay2D(const GameObject& other) const
{
	for (const auto& comp : components)
	{
		comp.second->OnCollisionStay2D(other);
	}
}

void GameObject::NotifyColliderLeave2D(const GameObject& other) const
{
	for (const auto& comp : components)
	{
		comp.second->OnCollisionExit2D(other);
	}
}

void GameObject::NotifyHitDealt(const HitEvent& event) const
{
	for (const auto& comp : components)
	{
		comp.second->OnHitDealt(event);
	}
}

void GameObject::NotifyHitTaken(const HitEvent& event) const
{
	for (const auto& comp : components)
	{
		comp.second->OnHitTaken(event);
	}
}
