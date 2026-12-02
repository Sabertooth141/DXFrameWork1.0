#include "Sampler.h"

Sampler::Sampler(Renderer& renderer, UINT slot, D3D11_FILTER filter, D3D11_TEXTURE_ADDRESS_MODE addressMode)
	: slot(slot)
{
	D3D11_SAMPLER_DESC sd = {};
	sd.Filter = filter;
	sd.AddressU = addressMode;
	sd.AddressV = addressMode;
	sd.AddressW = addressMode;
	sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sd.MinLOD = 0.f;
	sd.MaxLOD = D3D11_FLOAT32_MAX; // allow every mip level (0 would lock sampling to mip 0)

	GetDevice(renderer)->CreateSamplerState(&sd, &pSampler);
}

void Sampler::Bind(Renderer& renderer)
{
	GetContext(renderer)->PSSetSamplers(slot, 1, pSampler.GetAddressOf());
}
