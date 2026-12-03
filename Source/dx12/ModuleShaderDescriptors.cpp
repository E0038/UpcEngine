

#include "ModuleShaderDescriptors.h"

#include "Application.h"

bool ModuleShaderDescriptors::init()
{
    return Module::init();
}

bool ModuleShaderDescriptors::cleanUp()
{
    return Module::cleanUp();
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
