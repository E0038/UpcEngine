#pragma once
#include "Globals.h"
#include "Module.h"


class ModuleSampler : public Module
{
public:
    enum SampleTypes
    {
        LINEAR_WRAP,
        POINT_WRAP,
        LINEAR_CLAMP,
        POINT_CLAMP,
        LINEAR_BORDER,
        LINEAR_MIRROR,
        MAX_SAMPLERS
    };
    bool init() override;
    void CreateDefaultSamplers(ID3D12Device* device) const;

    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(int index)
    {
        return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), index,
                                             samplerDescriptorSize);
    }

    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(int index)
    {
        return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), index,
                                             samplerDescriptorSize);
    }
    [[nodiscard]] ComPtr<ID3D12DescriptorHeap> getHeap() const { return samplerHeap;}

private :
    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
};

