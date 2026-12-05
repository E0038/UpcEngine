#include "Globals.h"

#include "ShaderTable.h"
#include "Application.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleD3D12.h"


ShaderTable& ShaderTable::operator=(const ShaderTable& other)
{
    if (this != &other)
    {
        release();
        handle = other.handle;
        refCount = other.refCount;
        addRef();
    }

    return *this;
}

ShaderTable& ShaderTable::operator=(ShaderTable&& other) noexcept
{
    if (this != &other)
    {
        release();
        handle = other.handle;
        refCount = other.refCount;
        other.handle = 0;
        other.refCount = nullptr;
    }

    return *this;
}

ShaderTable::operator bool() const
{
    return app->getShaderDescriptors()->isValid(handle);
}

void ShaderTable::release()
{
    if (refCount && --(*refCount) == 0)
    {
        app->getShaderDescriptors()->deferRelease(handle);

        handle = 0;
        refCount = nullptr;
    }
}

void ShaderTable::createConstantBufferView(ID3D12Resource* resource, UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    D3D12_CONSTANT_BUFFER_VIEW_DESC viewDesc = {};
    if (resource)
    {
        D3D12_RESOURCE_DESC desc = resource->GetDesc();
        assert(desc.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER);

        viewDesc.BufferLocation = resource->GetGPUVirtualAddress();
        viewDesc.SizeInBytes = UINT(desc.Width);
    }

    ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();

    _ASSERTE(descriptors->isValid(handle));

    app->getDX12Module()->getDevice()->CreateConstantBufferView(&viewDesc, descriptors->getCPUHandleForSlot(handle, slot));
}

void ShaderTable::createTextureShaderResourceView(ID3D12Resource* resource, const UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    if (resource)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));
        auto _handle  = descriptors->getCPUHandleForSlot(handle, slot);
        app->getDX12Module()->getDevice()->CreateShaderResourceView(resource, nullptr, _handle);
    }
}

void ShaderTable::createTextureUnorderedAccessView(ID3D12Resource* resource, UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    if (resource)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));

        app->getDX12Module()->getDevice()->CreateUnorderedAccessView(resource, nullptr, nullptr,
                                                                     descriptors->getCPUHandleForSlot(handle, slot));
    }
}

void ShaderTable::createTexture2D_ShaderResourceView(ID3D12Resource* resource, DXGI_FORMAT format, UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    if (resource)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));

        D3D12_RESOURCE_DESC desc = resource->GetDesc();

        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc;
        viewDesc.Format = format;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.Texture2D.MostDetailedMip = 0;
        viewDesc.Texture2D.MipLevels = desc.MipLevels;
        viewDesc.Texture2D.PlaneSlice = 0;
        viewDesc.Texture2D.ResourceMinLODClamp = 0.0f;
        viewDesc.Texture2DArray.PlaneSlice = 0;
        viewDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;

        app->getDX12Module()->getDevice()->CreateShaderResourceView(resource, &viewDesc,
                                                               descriptors->getCPUHandleForSlot(handle, slot));
    }
}

void ShaderTable::createTexture2D_ShaderResourceView(ID3D12Resource* resource, UINT arraySlice, UINT mipSlice,
                                                     UINT8 slot) const
{
    if (resource)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));

        D3D12_RESOURCE_DESC desc = resource->GetDesc();

        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc;
        viewDesc.Format = desc.Format;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.Texture2DArray.MostDetailedMip = mipSlice;
        viewDesc.Texture2DArray.MipLevels = 1;
        viewDesc.Texture2DArray.FirstArraySlice = arraySlice;
        viewDesc.Texture2DArray.ArraySize = 1;
        viewDesc.Texture2DArray.PlaneSlice = 0;
        viewDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;

        app->getDX12Module()->getDevice()->CreateShaderResourceView(resource, &viewDesc,
                                                               descriptors->getCPUHandleForSlot(handle, slot));
    }
}

void ShaderTable::createCubeTextureSRV(ID3D12Resource* resource, UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    if (resource)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = resource->GetDesc().Format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.TextureCube.MostDetailedMip = 0;
        srvDesc.TextureCube.MipLevels = -1;
        srvDesc.TextureCube.ResourceMinLODClamp = 0.0f;

        app->getDX12Module()->getDevice()->CreateShaderResourceView(resource, &srvDesc,
                                                               descriptors->getCPUHandleForSlot(handle, slot));
    }
}

void ShaderTable::createNullTexture2D_SRV(UINT8 slot) const
{
    _ASSERTE(slot < ModuleShaderDescriptors::DESCRIPTORS_PER_TABLE);

    if (handle != 0)
    {
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        _ASSERTE(descriptors->isValid(handle));

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // Standard format
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.MipLevels = 1;
        srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

        app->getDX12Module()->getDevice()->CreateShaderResourceView(nullptr, &srvDesc,
                                                               descriptors->getCPUHandleForSlot(handle, slot));
    }
}

void ShaderTable::addRef()
{
    if (refCount) ++(*refCount);
}

D3D12_GPU_DESCRIPTOR_HANDLE ShaderTable::getGPUHandle(UINT8 slot) const
{
    return app->getShaderDescriptors()->getGPUHandleForSlot(handle, slot);
}

D3D12_CPU_DESCRIPTOR_HANDLE ShaderTable::getCPUHandle(UINT8 slot) const
{
    return app->getShaderDescriptors()->getCPUHandleForSlot(handle, slot);
}
