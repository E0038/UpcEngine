#include "ModuleCamera.h"
#include "Application.h"
#include "ModuleD3D12.h"

bool ModuleCamera::init()
{
    viewMatrix = Matrix::CreateLookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero, Vector3::Up);
    aspectRatio = static_cast<float>(app->getDX12Module()->getWindowWidth()) / static_cast<float>(app->getDX12Module()->
        getWindowHeight());
    return true;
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

Matrix ModuleCamera::getPerspectiveProjection() const
{
    return Matrix::CreatePerspectiveFieldOfView(fov, aspectRatio, nearPlane, farPlane);
}
