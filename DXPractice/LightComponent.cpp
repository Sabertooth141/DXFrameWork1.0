#include "LightComponent.h"

#include "GameContext.h"
#include "GameObject.h"
#include "Light.h"

LightData LightComponent::ToLightData() const
{
	LightData data{};

	const TransformComponent* transform = owner->GetTransform();
	data.lightPos = transform->GetPosition();
	data.ambient = ambient;
	data.diffuseColor = color;
	data.diffuseIntensity = intensity;
	data.attConst = attConst;
	data.attLin = attLin;
	data.attQuad = attQuad;
	data.rimColor = rimColor;
	data.rimPower = rimPower;

	if (type == LightType::DIRECTIONAL)
	{
		const DirectX::XMFLOAT3 rotation = transform->GetRotation();
		const DirectX::XMMATRIX rotMatrix = DirectX::XMMatrixRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);
		const DirectX::XMVECTOR forward = DirectX::XMVector3TransformNormal(DirectX::XMVectorSet(0.f, 0.f, 1.f, 0.f), rotMatrix);
		DirectX::XMStoreFloat3(&data.lightDir, DirectX::XMVector3Normalize(forward));
		data.lightType = lightTypeDirectional;
	}
	else
	{
		data.lightType = lightTypePoint;
	}

	return data;
}

void LightComponent::OnAttach(GameContext& context)
{
	IComponent::OnAttach(context);

	context.renderSys.Register(this);
}
