

#include "ModuleCamera.h"
#include "Application.h"

ModuleCamera::ModuleCamera()
{

}

void ModuleCamera::lookAt(const Vector3& target)
{
    //todo impl
}

void ModuleCamera::onResize(unsigned _width, unsigned _height)
{
    width = _width;
    height = _height;

    //todo calc aspect ratio
    aspectRatio = static_cast<float>(width) / static_cast<float>(height);
}
