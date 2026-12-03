#pragma once
#include "Globals.h"
#include "Module.h"


class ModuleCamera : public Module
{
public:
    ModuleCamera();
    void lookAt(const Vector3& target);
    void onResize(unsigned width, unsigned height);

    [[nodiscard]] Matrix view_matrix() const { return viewMatrix; }
    [[nodiscard]] Matrix projection_matrix() const { return projectionMatrix; }
    [[nodiscard]] float getFov() const { return fov; }
    [[nodiscard]] float getAspectRatio() const { return aspectRatio; }

    void Up();
    void Down();
    void Left();
    void Right();

    void setFov(const float _fov)
    {
        this->fov = _fov;
    }

    void setAspectRatio(float aspect_ratio)
    {
        aspectRatio = aspect_ratio;
    }

private:
    Quaternion rotationDelta;
    Matrix viewMatrix;
    Matrix projectionMatrix;
    float fov;
    float aspectRatio;
    float delta;
    unsigned width;
    unsigned height;


};
