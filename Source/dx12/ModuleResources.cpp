#include "Globals.h"
#include "ModuleResources.h"

#include "Application.h"
#include "ModuleD3D12.h"

bool ModuleResources::init()
{
    ModuleD3D12* d3d12 = app->getModuleD3();
    ID3D12Device4* device = d3d12->getDevice();

    bool ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)));
    ok = ok && SUCCEEDED(
        device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&
            commandList)));
    ok = ok && SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

    return ok;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name)
{
    if (size == 0) size = sizeof(data);
    ComPtr<ID3D12Resource> buffer = createEmptyDefaultBuffer(size, name);

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, data, size);
    buffer->Unmap(0, nullptr);

    return buffer;
}


ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const char* name)
{
    if (size == 0) size = sizeof(data);

    auto defBuff = createEmptyDefaultBuffer(size, name);
    auto uploadBuff = createEmptyUploadBuffer(size, "tmp_upload_buff");

    ModuleD3D12* d3d12 = app->getModuleD3();
    auto queue = d3d12->getDrawCommandQueue();

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    uploadBuff->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, data, size);
    uploadBuff->Unmap(0, nullptr);
    commandList->CopyBufferRegion(defBuff.Get(), 0, uploadBuff.Get(), 0, size);
    commandList->Close();

    ID3D12CommandList* commandLists[] = {commandList.Get()};

    queue->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

    d3d12->flush();

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    return defBuff;
}

ComPtr<ID3D12Resource> ModuleResources::createEmptyUploadBuffer(const size_t size, const char* name)
{
    ModuleD3D12* d3d12 = app->getModuleD3();
    ID3D12Device2* device = d3d12->getDevice();

    ComPtr<ID3D12Resource> buffer;

    auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                    IID_PPV_ARGS(&buffer));
    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }
    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createEmptyDefaultBuffer(const size_t size, const char* name)
{
    ModuleD3D12* d3d12 = app->getModuleD3();
    ID3D12Device2* device = d3d12->getDevice();

    ComPtr<ID3D12Resource> buffer;

    auto heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                    IID_PPV_ARGS(&buffer));
    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }

    return buffer;
}
