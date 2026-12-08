#pragma once
#include "Globals.h"
#include "Module.h"

#ifndef DRIVER_3D_VK
class ModuleCamera : public Module
{
public:
    static constexpr float MAX_FAR_PLANE = 1000.0f;
    static constexpr float MIN_NEAR_PLANE = 0.1f;
    static constexpr float ROTATION_SPEED = 25.0f;
    static constexpr float TRANSLATION_SPEED = 2.5f;
    static constexpr float GAMEPAD_TRIGGER_SPEED = 0.25f;
    static constexpr float KEYBOARD_SPEED = 0.65f;
    static constexpr float MOUSE_SCROLL_SPEED = 0.25f;

    bool init() override;
    void update() override;
    void moveAt(const Vector3& target);
    void onResize(unsigned width, unsigned height);

    [[nodiscard]] Matrix getViewMatrix() const { return viewMatrix; }
    [[nodiscard]] float getFov() const { return fov; }
    [[nodiscard]] float getAspectRatio() const { return aspectRatio; }
    [[nodiscard]] float getNearPlane() const { return nearPlane; }
    [[nodiscard]] float getFarPlane() const { return farPlane; }
    [[nodiscard]] Matrix getPerspectiveProjection() const;
    [[nodiscard]] Quaternion getRotation() const { return rotation; }
    [[nodiscard]] Matrix getCamera() const { return camera; }

    void setFov(const float _fov)
    {
        this->fov = _fov;
    }

    void setAspectRatio(float aspect_ratio)
    {
        aspectRatio = aspect_ratio;
    }

private:
    void updateFromParams();

    Matrix viewMatrix;
    Matrix model = Matrix::Identity;
    Matrix camera;
    Vector3 position;
    Quaternion rotation;
    float nearPlane = MIN_NEAR_PLANE;
    float farPlane = MAX_FAR_PLANE;
    int mouseLastX = 0;
    int mouseLastY = 0;
    float fov = XM_PIDIV4;
    float aspectRatio = 0;
    unsigned width = 0;
    unsigned height = 0;
    uint64_t lastTime = 0;
    uint64_t elapsedTime = 0;
    bool enableInput = true;
    int lastMouseWheelVal = 0;

    struct Params
    {
        float polar;
        float azimuthal;
        Vector3 translation;
    };

    Params params = {.polar = 0.0f, .azimuthal = 0.0f, .translation = {0.0f, 2.0f, 10.0f}};
};
#else
#include <glm/gtc/quaternion.hpp>

class ModuleCamera : public Module
{
public:
    static constexpr float MAX_FAR_PLANE = 1000.0f;
    static constexpr float MIN_NEAR_PLANE = 0.1f;
    static constexpr float ROTATION_SPEED = 25.0f;
    static constexpr float TRANSLATION_SPEED = 2.5f;
    static constexpr float GAMEPAD_TRIGGER_SPEED = 0.25f;
    static constexpr float KEYBOARD_SPEED = 0.65f;
#ifdef USING_SDL
    static constexpr float MOUSE_SCROLL_SPEED = 0.75f;// the sdl implementation feel slower increase the speed
#else
    static constexpr float MOUSE_SCROLL_SPEED = 0.25f;
#endif

    bool init() override;
    void update() override;
    void moveAt(const glm::vec3& target);
    void onResize(unsigned width, unsigned height);

    [[nodiscard]] glm::mat4 getViewMatrix() const { return viewMatrix; }
    [[nodiscard]] float getFov() const { return fov; }
    [[nodiscard]] float getAspectRatio() const { return aspectRatio; }
    [[nodiscard]] float getNearPlane() const { return nearPlane; }
    [[nodiscard]] float getFarPlane() const { return farPlane; }
    [[nodiscard]] glm::mat4 getPerspectiveProjection() const;
    [[nodiscard]] glm::quat getRotation() const { return rotation; }
    [[nodiscard]] glm::mat4 getCamera() const { return camera; }

    void setFov(const float _fov)
    {
        this->fov = _fov;
    }

    void setAspectRatio(float aspect_ratio)
    {
        aspectRatio = aspect_ratio;
    }

private:
    void updateFromParams();

    glm::mat4 viewMatrix;
    glm::mat4 model = glm::mat4(1.0f);// identity mat4
    glm::mat4 camera;
    glm::vec3 position;
    glm::quat rotation;
    float nearPlane = MIN_NEAR_PLANE;
    float farPlane = MAX_FAR_PLANE;
    int mouseLastX = 0;
    int mouseLastY = 0;
    float fov = glm::quarter_pi<float>();
    float aspectRatio = 0;
    unsigned width = 0;
    unsigned height = 0;
    uint64_t lastTime = 0;
    uint64_t elapsedTime = 0;
    bool enableInput = true;
    int lastMouseWheelVal = 0;

    struct Params
    {
        float polar;
        float azimuthal;
        glm::vec3 translation;
    };

    Params params = {.polar = 0.0f, .azimuthal = 0.0f, .translation = {0.0f, 2.0f, 10.0f}};
};
#endif
