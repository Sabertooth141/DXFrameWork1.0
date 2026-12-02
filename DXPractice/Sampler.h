#pragma once
#include "Bindable.h"

class Sampler : public Bindable
{
public:
	Sampler(Renderer& renderer, UINT slot = 0,
	        D3D11_FILTER filter = D3D11_FILTER_MIN_MAG_MIP_POINT,
	        D3D11_TEXTURE_ADDRESS_MODE addressMode = D3D11_TEXTURE_ADDRESS_CLAMP);
	void Bind(Renderer& renderer) override;

private:
	Microsoft::WRL::ComPtr<ID3D11SamplerState> pSampler;
	UINT slot;
};
