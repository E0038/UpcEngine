#include "Globals.h"
#include "ModuleShaderDescriptors.h"

#include "Application.h"

bool ModuleShaderDescriptors::init()
{
    auto d3d12 = app->getDX12Module();
    auto device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = NUM_DESCRIPTORS * DESCRIPTORS_PER_TABLE;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;

    device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap));

    samplerHeap->SetName(L"Shader Descriptors Heap");

    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    gpuHandleStart = samplerHeap->GetGPUDescriptorHandleForHeapStart();
    cpuHandleStart = samplerHeap->GetCPUDescriptorHandleForHeapStart();

    return true;
}

void ModuleShaderDescriptors::preRender()
{
    collectGarbage();
}

ShaderTable ModuleShaderDescriptors::allocTable()
{
    UINT handle = alloc();

    _ASSERTE(handles.validHandle(handle));

    return {handle, &refCounts[indexFromHandle(handle)]};
}

void ModuleShaderDescriptors::deferRelease(UINT handle)
{
    if (handle)
    {
        handles.deferRelease(handle, app->getDX12Module()->getFrameIdx());
    }
}

void ModuleShaderDescriptors::collectGarbage()
{
    handles.collectGarbage(app->getDX12Module()->getLastCompletedFrame());
}
