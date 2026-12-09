#pragma once
#include "Globals.h"

class ImGuiPass;

/**
Class to hold the required resources to render a scene in a ImGui window.
 */
class SceneRenderTarget
{
public:

    /**
     * Creates the color/depth resources.
     * The caller is responsible for waiting for the GPU (ModuleD3D12::flush())
     * before releasing resources that may still be in use.
     */
    bool create(ID3D12Device5* device, ImGuiPass* imGuiPass, UINT width, UINT height);

    /**
     * Transitions the texture to RENDER_TARGET.
     */
    void begin(ID3D12GraphicsCommandList* commandList) const;
    /**
     * Transitions the texture back.
     */
    void end(ID3D12GraphicsCommandList* commandList) const;

    // [[nodiscard]] ID3D12Resource* getColor() const { return color.Get(); }
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE getRTV() const;
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE getDSV() const;
    [[nodiscard]] ImTextureID getTextureID() const { return gpuSrv.ptr; }
    [[nodiscard]] UINT getWidth() const { return width; }
    [[nodiscard]] UINT getHeight() const { return height; }
    [[nodiscard]] float getAspectRatio() const
    {
        //prevent div by zero if the dimensions are not set.
        return height != 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
    }
    [[nodiscard]] bool isValid() const { return color != nullptr; }

private:
    bool createResources(ID3D12Device5* device, UINT w, UINT h);
    void releaseResources();

    ComPtr<ID3D12Resource> color;
    ComPtr<ID3D12Resource> depth;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12DescriptorHeap> dsvHeap;
    UINT srvSlot = 0;
    D3D12_GPU_DESCRIPTOR_HANDLE gpuSrv = {};
    UINT width = 0;
    UINT height = 0;
};
