#pragma once
#include "Globals.h"
#include "dx12/ModuleD3D12.h"


class Exercise1 :  public ModuleD3D12
{
public:
    explicit Exercise1(HWND h_wnd)
        : ModuleD3D12(h_wnd)
    {
    }

    void render() override;
};


