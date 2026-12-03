#include "ModuleSampler.h"

#include "Application.h"
#include "ModuleD3D12.h"

bool ModuleSampler::init()
{
    auto device = app->getDX12Module()->getDevice();
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = MAX_SAMPLERS;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap));
    samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    CreateDefaultSamplers(device); // e.g. linear wrap, point clamp
    return true;
}


void ModuleSampler::CreateDefaultSamplers(ID3D12Device* device) const
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplerHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_SAMPLER_DESC samplers[] = {
        {
            // 1. Linear wrap
            .Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            .AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP, .AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            .AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            .MipLODBias = 0.0f, // MipLODBias
            .MaxAnisotropy = 1, // MaxAnisotropy
            .ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS, // ignored for non-comparison filters
            .BorderColor = {0, 0, 0, 0}, // BorderColor (unused)
            .MinLOD = 0.0f, .MaxLOD = D3D12_FLOAT32_MAX // MinLOD, MaxLOD
        },
        // 2. Point clamp ...
    };
    for (auto& sampler : samplers)
    {
        device->CreateSampler(&sampler, cpuHandle);
        cpuHandle.ptr += samplerDescriptorSize; // next slot
    }
}
