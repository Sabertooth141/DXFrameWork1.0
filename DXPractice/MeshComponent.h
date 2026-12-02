#pragma once
#include <memory>
#include <vector>

#include "IComponent.h"
#include "DrawableBase.h"
#include "MeshData.h"
#include "TransformComponent.h"

class Texture;
/**
 * handles vertices, indices, binds VB IB and topology on construct
 * takes component class as interface, drawableBase as base class
 */
class MeshComponent : public IComponent, public DrawableBase<MeshComponent>
{
public:
	MeshComponent(Renderer& renderer, const MeshData& meshData, TransformComponent& transformComp,
	              ID3D11ShaderResourceView* albedo = nullptr);
	MeshComponent(Renderer& renderer, const SkinnedMeshData& meshData, TransformComponent& transformComp,
	              ID3D11ShaderResourceView* albedo = nullptr);
	void Update(float deltaTime) override;

	const std::string& GetMaterialName() const
	{
		return materialName;
	}

	void SetAlbedo(ID3D11ShaderResourceView* srv);

private:
	void Init(Renderer& renderer, const std::vector<unsigned int>& indices, TransformComponent& transformComp,
	          ID3D11ShaderResourceView* albedo);

private:
	std::string materialName;
	Texture* albedoTexture = nullptr;
};
