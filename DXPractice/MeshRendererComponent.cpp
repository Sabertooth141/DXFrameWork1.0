#include "MeshRendererComponent.h"

#include "GameContext.h"
#include "GameObject.h"
#include "MaterialComponent.h"
#include "SkeletalAnimatorComponent.h"

void MeshRendererComponent::Render(Renderer& renderer)
{
	if (!isEnabled)
	{
		return;
	}

	MaterialComponent* material = owner->GetComponent<MaterialComponent>();
	if (!material)
	{
		return;
	}

	material->Bind(renderer);
	sampler->Bind(renderer);

	if (auto* animator = owner->GetComponent<SkeletalAnimatorComponent>())
	{
		animator->BindPalette(renderer);
	}

	
	renderer.SetCullEnabled(!doubleSided);

	for (auto& mesh : owner->GetMeshes())
	{
		mesh->Draw(renderer);
	}

	renderer.SetCullEnabled(true);
}

void MeshRendererComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	sampler = std::make_unique<Sampler>(context.renderer, 0, D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_TEXTURE_ADDRESS_WRAP);

	context.renderSys.Register(this);
}
