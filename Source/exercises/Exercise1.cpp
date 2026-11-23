#include "Globals.h"
#include "Exercise1.h"


void Exercise1::render()
{

    ID3D12GraphicsCommandList* commandList = getCommandList();

    commandList->Reset(getCommandAllocator(), nullptr);

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    // just red
    float clearColor[] = {1.0f, 0, 0, 1.0f};
    commandList->ClearRenderTargetView(getRenderTargetDescriptor(), clearColor, 0, nullptr);
    // imGui->record(commandList);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                   D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();
    ID3D12CommandList* commandLists[] = {commandList};
    getDrawCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
}
