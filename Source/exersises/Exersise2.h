#pragma once
#include "dx12/ModuleD3D12.h"

class Exersise2 :public Module
{
public:
    Exersise2()
    {
    }

	void render() override;
	bool init() override;
private:
	ComPtr<ID3D12Resource>      vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW    vertexBufferView;
	ComPtr<ID3D12Resource>      bufferUploadHeap;
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pso;
};

