#pragma once
#include "Globals.h"
#include "Module.h"
#include "ShaderTable.h"
#include "dx12/util/DeferredFreeHandleManager.h"

class ModuleShaderDescriptors : public Module
{
public:
    static constexpr unsigned int DESCRIPTORS_PER_TABLE = 8;
    static constexpr unsigned int NUM_DESCRIPTORS = 1 << 12;

    bool init() override;
    void preRender() override;
    ShaderTable allocTable();
    [[nodiscard]] bool isValid(unsigned int handle) const { return handles.validHandle(handle); }
    [[nodiscard]] unsigned int indexFromHandle(UINT handle) const { return handles.indexFromHandle(handle); }
    [[nodiscard]] unsigned int alloc() { return handles.allocHandle(); }
    void release(UINT handle) { if (handle) handles.freeHandle(handle); }
    void deferRelease(UINT handle);
    void collectGarbage();

    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandleForSlot(unsigned int handle, UINT8 slot) const
    {
        return CD3DX12_CPU_DESCRIPTOR_HANDLE(cpuHandleStart,
                                             handles.indexFromHandle(handle) * DESCRIPTORS_PER_TABLE + slot,
                                             descriptorSize);
    }

    [[nodiscard]] D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandleForSlot(unsigned int handle, UINT8 slot) const
    {
        return CD3DX12_GPU_DESCRIPTOR_HANDLE(gpuHandleStart,
                                             handles.indexFromHandle(handle) * DESCRIPTORS_PER_TABLE + slot,
                                             descriptorSize);
    }

    [[nodiscard]] ComPtr<ID3D12DescriptorHeap> getHeap() const { return samplerHeap; };

private:
    ComPtr<ID3D12GraphicsCommandList4> commandList;
    ComPtr<ID3D12CommandAllocator> commandAllocator;
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandleStart = {0};
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandleStart = {0};
    uint32_t nextFreeSlot = 0;
    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
    typedef DeferredFreeHandleManager<NUM_DESCRIPTORS> Handles;
    Handles handles;
    UINT descriptorSize = 0;
    std::array<UINT, NUM_DESCRIPTORS> refCounts = {0};
};
