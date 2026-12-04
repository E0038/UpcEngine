#include "Globals.h"
#include "Exercise2.h"

#include "Application.h"
#include "../dx12/util/ReadData.h"
#include "dx12/ModuleResources.h"

struct Vertex
{
    float x, y, z;
};

bool Exercise2::init()
{
    bool ok = true;
	auto device = app->getDX12Module()->getDevice();

    Vertex vertexData[3] = {
        {-1.0f, -1.0f, 0.0f }, // 0
        { 0.0f, 1.0f, 0.0f }, // 1
        { 1.0f, -1.0f, 0.0f } // 2
    };
    vertexBuffer = app->getResources()->createDefaultBuffer(vertexData, sizeof(vertexData), "Ex2Buffer");

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    vertexBufferView.SizeInBytes = sizeof(vertexData);

    //root signature
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
        return false;
    if (FAILED(
        device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(& rootSignature))))
        return false;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    psoDesc.pRootSignature = rootSignature.Get();


    if (ok)
    {
        //shaders
        auto dataVS = DX::ReadData(L"ex2VertexS.cso");
        auto dataPS = DX::ReadData(L"Ex2PixelS.cso");
        psoDesc.VS = {.pShaderBytecode = dataVS.data(), .BytecodeLength = dataVS.size()};
        psoDesc.PS = {.pShaderBytecode = dataPS.data(), .BytecodeLength = dataPS.size()};
        D3D12_INPUT_ELEMENT_DESC layout[] = {
            {
                .SemanticName = "MY_POSITION", .SemanticIndex = 0, .Format = DXGI_FORMAT_R32G32B32_FLOAT,
                .InputSlot = 0, .AlignedByteOffset = 0,
                .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
                .InstanceDataStepRate = 0
            }
        };
        psoDesc.InputLayout = {
            .pInputElementDescs = layout,
            .NumElements = sizeof(layout) / sizeof(D3D12_INPUT_ELEMENT_DESC)
        };
        psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
        psoDesc.NumRenderTargets = 1;
        psoDesc.SampleDesc = {.Count = 1, .Quality = 0};
        psoDesc.SampleMask = 0xffffffff;
        psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
        psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
        ok = SUCCEEDED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
    }


    return ok;
}

void Exercise2::render()
{
    ModuleD3D12* d3d12 = app->getDX12Module();
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    commandList->Reset(d3d12->getCommandAllocator(), pso.Get());

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    const LONG width = d3d12->getWindowWidth();
    const LONG height = d3d12->getWindowHeight();

    D3D12_VIEWPORT viewport{
        .TopLeftX = 0.0, .TopLeftY = 0.0,
        .Width = static_cast<float>(width), .Height = static_cast<float>(height),
        .MinDepth = 0.0, .MaxDepth = 1.0
    };
    D3D12_RECT scissor{0, 0, width, height};

    float clearColor[] = {0.2f, 0.2f, 0.2f, 1.0f};
    D3D12_CPU_DESCRIPTOR_HANDLE rt = d3d12->getRenderTargetDescriptor();
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);
    commandList->OMSetRenderTargets(1, &rt, false, nullptr);
    commandList->ClearRenderTargetView(rt, clearColor, 0, nullptr);
    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST); // set the primitive topology
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
    commandList->DrawInstanced(3, 1, 0, 0); // finally draw 3 vertices (draw the triangle)

    app->getDX12Module()->getImGUI()->record(commandList);  // set the vertex buffer (using the vertex buffer view)

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                   D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    if (SUCCEEDED(commandList->Close()))
    {
        ID3D12CommandList* commandLists[] = {commandList};
        d3d12->getDrawCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
    }
}
