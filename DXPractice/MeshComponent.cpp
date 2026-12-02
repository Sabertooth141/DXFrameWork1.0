#include "MeshComponent.h"

#include "Texture.h"
#include "Topology.h"
#include "TransformCBuffer.h"
#include "VertexBuffer.h"

MeshComponent::MeshComponent(Renderer& renderer, const MeshData& meshData, TransformComponent& transformComp,
                             ID3D11ShaderResourceView* albedo)
	: materialName(meshData.material.name)
{
	AddBind(std::make_unique<VertexBuffer>(renderer, meshData.vertices));
	Init(renderer, meshData.indices, transformComp, albedo);
}

MeshComponent::MeshComponent(Renderer& renderer, const SkinnedMeshData& meshData, TransformComponent& transformComp,
                             ID3D11ShaderResourceView* albedo)
	: materialName(meshData.material.name)
{
	AddBind(std::make_unique<VertexBuffer>(renderer, meshData.vertices));
	Init(renderer, meshData.indices, transformComp, albedo);
}

void MeshComponent::SetAlbedo(ID3D11ShaderResourceView* srv)
{
	assert(albedoTexture && "SetAlbedo: this mesh has no texture slot (sprite quad?)");
	if (albedoTexture)
	{
		albedoTexture->SetSrv(srv);
	}
}

void MeshComponent::Init(Renderer& renderer, const std::vector<unsigned int>& indices,
                         TransformComponent& transformComp, ID3D11ShaderResourceView* albedo)
{
	AddIndexBuffer(std::make_unique<IndexBuffer>(renderer, indices));
	AddBind(std::make_unique<TransformCBuffer>(renderer, transformComp));

	// sprites pass nothing: their texture is bound by SpriteRendererComponent before Draw, and must not be overwritten
	if (albedo)
	{
		auto texture = std::make_unique<Texture>(albedo, 0);
		albedoTexture = texture.get();
		AddBind(std::move(texture));
	}

	if (!IsStaticInit())
	{
		AddStaticBind(std::make_unique<Topology>(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST));
	}
}

void MeshComponent::Update(float deltaTime)
{
	IComponent::Update(deltaTime);
}
