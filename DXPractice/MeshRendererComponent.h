#pragma once
#include <mutex>

#include "IComponent.h"
#include "Sampler.h"

class MeshRendererComponent : public IComponent
{
public:
	void Render(Renderer& renderer);

	void OnAttach(GameContext& context) override;

public:
	bool isEnabled = true;
	bool castShadows = true;
	bool doubleSided = false;

private:
	std::unique_ptr<Sampler> sampler;
};
