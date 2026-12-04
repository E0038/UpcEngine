#pragma once
#include "Globals.h"
#include "Module.h"


class ModuleCamera : public Module
{
public:
    static constexpr float MAX_FAR_PLANE = 1000.0f;
    static constexpr float MIN_NEAR_PLANE = 0.1f;

    bool init() override;
    void lookAt(const Vector3& target);
    void onResize(unsigned width, unsigned height);

    [[nodiscard]] Matrix getViewMatrix() const { return viewMatrix; }
    [[nodiscard]] float getFov() const { return fov; }
    [[nodiscard]] float getAspectRatio() const { return aspectRatio; }
    [[nodiscard]] float getNearPlane() const { return nearPlane; }
    [[nodiscard]] float getFarPlane() const { return farPlane; }
    Matrix getPerspectiveProjection() const;

    // void Up();
    // void Down();
    // void Left();
    // void Right();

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
    Matrix model = Matrix::Identity;
    float nearPlane = MIN_NEAR_PLANE;
    float farPlane = MAX_FAR_PLANE;
    float fov = XM_PIDIV4;
    float aspectRatio = 0;
    unsigned width = 0;
    unsigned height = 0;
};
