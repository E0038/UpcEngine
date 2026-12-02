#pragma once
#include "Globals.h"
#include "Module.h"

class ModuleResources: public Module
{

public:
    bool init() override;
    ComPtr<ID3D12Resource> createUploadBuffer(const void* data,size_t size=0, const char* name=nullptr);
    ComPtr<ID3D12Resource> createEmptyUploadBuffer(size_t size, const char* name=nullptr);
    ComPtr<ID3D12Resource> createDefaultBuffer(const void* data,size_t size=0, const char* name=nullptr);
    ComPtr<ID3D12Resource> createEmptyDefaultBuffer(size_t size, const char* name=nullptr);
    // ComPtr<ID3D12Resource> createTexture(const void* data,size_t size=0, const char* name=nullptr);
    // ComPtr<ID3D12Resource> loadTexture(const char* fp, const char* name=nullptr);

private:
    ComPtr<ID3D12GraphicsCommandList4> commandList;
    ComPtr<ID3D12CommandAllocator> commandAllocator;
};
