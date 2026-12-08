#include "Globals.h"
#include "Application.h"
#include "input/GamePad.h"
#include "input/Keyboard.h"
#include "input/Mouse.h"
#include "core/ModuleCamera.h"

#ifdef DRIVER_3D_DX12
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

bool ModuleCamera::init()
{
    aspectRatio = static_cast<float>(app->getWindowWidth()) / static_cast<float>(app->getWindowHeight());

    position = Vector3(0.0f, 10.0f, 10.0f);
    rotation = Quaternion::CreateFromAxisAngle(Vector3(0.0f, 1.0f, 0.0f), XMConvertToRadians(0.0f));

    camera = Matrix::CreateFromQuaternion(rotation);
    camera.Translation(position);

    Quaternion invRot;
    rotation.Inverse(invRot);

    viewMatrix = Matrix::CreateFromQuaternion(invRot);
    viewMatrix.Translation(-position);

    viewMatrix = Matrix::CreateLookAt(position, Vector3::Zero, Vector3::Up);

    lastTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    return true;
}

void ModuleCamera::update()
{
    UINT64 currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedTime = currentMilis - lastTime;
    lastTime = currentMilis;
    Mouse& mouse = Mouse::Get();
    const Mouse::State& mouseState = mouse.GetState();

    if (enableInput)
    {
        Keyboard& keyboard = Keyboard::Get();
        GamePad& pad = GamePad::Get();

        const Keyboard::State& keyState = keyboard.GetState();
        GamePad::State padState = pad.GetState(0);

        const float elapsedSec = elapsedTime * 0.001f;
        const bool shiftIsPressed = keyState.LeftShift || keyState.RightShift;
        const bool ctrlIsPressed = keyState.LeftControl || keyState.RightControl;
        const bool altIsPressed = keyState.LeftAlt || keyState.RightAlt;
        const float speedIncr = shiftIsPressed ? 2.0f : 1.0f;

        Vector3 translate = Vector3::Zero;
        Vector2 rotate = Vector2::Zero;

        if (mouseState.scrollWheelValue != lastMouseWheelVal)
        {
            const auto diff = static_cast<float>(mouseState.scrollWheelValue - lastMouseWheelVal);
            lastMouseWheelVal = mouseState.scrollWheelValue;
            // don't use the shift speed increment the increase in scrollWheelValue should already give a speed boost
            translate.z -= MOUSE_SCROLL_SPEED * elapsedSec * diff;
        }
        if (altIsPressed && mouseState.leftButton)
        {
            rotate.x = static_cast<float>(mouseLastX - mouseState.x) * 0.002f;
            rotate.y = static_cast<float>(mouseLastY - mouseState.y) * 0.002f;
        }


        // Check game pad
        if (padState.IsConnected())
        {
            rotate.x = -padState.thumbSticks.rightX * elapsedSec;
            rotate.y = -padState.thumbSticks.rightY * elapsedSec;

            translate.x = padState.thumbSticks.leftX * elapsedSec;
            translate.z = -padState.thumbSticks.leftY * elapsedSec;

            if (padState.IsLeftTriggerPressed())
            {
                translate.y = GAMEPAD_TRIGGER_SPEED * elapsedSec;
            }
            else if (padState.IsRightTriggerPressed())
            {
                translate.y -= GAMEPAD_TRIGGER_SPEED * elapsedSec;
            }
        }

        if (ctrlIsPressed)
        {
            if (keyState.W || keyState.Up) rotate.y += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.S || keyState.Down) rotate.y -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.A || keyState.Left) rotate.x += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.D || keyState.Right) rotate.x -= KEYBOARD_SPEED * speedIncr * elapsedSec;
        }
        else
        {
            if (keyState.W || keyState.Up) translate.z -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.S || keyState.Down) translate.z += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.A || keyState.Left) translate.x -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.D || keyState.Right) translate.x += KEYBOARD_SPEED * speedIncr * elapsedSec;
        }

        if (keyState.Q) translate.y += KEYBOARD_SPEED * speedIncr * elapsedSec;
        if (keyState.E) translate.y -= KEYBOARD_SPEED * speedIncr * elapsedSec;

        Vector3 localDir = Vector3::Transform(translate, rotation);
        params.translation += localDir * TRANSLATION_SPEED;
        params.polar += XMConvertToRadians(ROTATION_SPEED * rotate.x);
        params.azimuthal += XMConvertToRadians(ROTATION_SPEED * rotate.y);
    }

    // Updates camera view

    updateFromParams();

    mouseLastX = mouseState.x;
    mouseLastY = mouseState.y;
}

void ModuleCamera::moveAt(const Vector3& target)
{
    position = target;
    params.translation = target;
    Vector3 forward = Vector3::Zero - target;
    if (forward.LengthSquared() > 1e-8f)
    {
        forward.Normalize();

        // Invert the rotation built in updateFromParams():
        float y = forward.y;
        if (y > 1.0f)  y = 1.0f;
        if (y < -1.0f) y = -1.0f;
        // question: does directx have specialized math functions for this or std is fine ?
        params.azimuthal = std::asin(y);
        params.polar     = std::atan2(-forward.x, -forward.z);
    }

    updateFromParams();

    lastTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void ModuleCamera::onResize(unsigned _width, unsigned _height)
{
    width = _width;
    height = _height;

    aspectRatio = static_cast<float>(width) / static_cast<float>(height);
}

Matrix ModuleCamera::getPerspectiveProjection() const
{
    return Matrix::CreatePerspectiveFieldOfView(fov, aspectRatio, nearPlane, farPlane);
}

void ModuleCamera::updateFromParams()
{
    const Quaternion rotation_polar = Quaternion::CreateFromAxisAngle(Vector3(0.0f, 1.0f, 0.0f), params.polar);
    const Quaternion rotation_azimuthal = Quaternion::CreateFromAxisAngle(Vector3(1.0f, 0.0f, 0.0f), params.azimuthal);
    rotation = rotation_azimuthal * rotation_polar;
    position = params.translation;

    Quaternion invRot;
    rotation.Inverse(invRot);

    viewMatrix = Matrix::CreateFromQuaternion(invRot);
    viewMatrix.Translation(Vector3::Transform(-position, invRot));

    camera = Matrix::CreateFromQuaternion(rotation);
    camera.Translation(position);
}
#elif DRIVER_3D_VK
#include <glm/gtc/quaternion.hpp>

bool ModuleCamera::init()
{
    aspectRatio = static_cast<float>(app->getWindowWidth()) / static_cast<float>(app->getWindowHeight());

    position = glm::vec3(0.0f, 10.0f, 10.0f);
    rotation = glm::angleAxis(glm::radians(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    camera = glm::mat4_cast(rotation);
    camera[3] = glm::vec4(position, 1.0f);

    const glm::quat invRot = glm::inverse(rotation);

    viewMatrix = glm::mat4_cast(invRot);
    viewMatrix[3] = glm::vec4(-position, 1.0f);

    viewMatrix = glm::lookAt(position, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    lastTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    return true;
}

void ModuleCamera::update()
{
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedTime = currentMilis - lastTime;
    lastTime = currentMilis;
    Mouse& mouse = Mouse::Get();
    const Mouse::State& mouseState = mouse.GetState();

    if (enableInput)
    {
        Keyboard& keyboard = Keyboard::Get();
        // GamePad& pad = GamePad::Get();

        const Keyboard::State& keyState = keyboard.GetState();
        // GamePad::State padState = pad.GetState(0);

        const float elapsedSec = elapsedTime * 0.001f;
        const bool shiftIsPressed = keyState.LeftShift || keyState.RightShift;
        const bool ctrlIsPressed = keyState.LeftControl || keyState.RightControl;
        const bool altIsPressed = keyState.LeftAlt || keyState.RightAlt;
        const float speedIncr = shiftIsPressed ? 2.0f : 1.0f;

        auto translate = glm::vec3(0.0f);
        auto rotate = glm::vec2(0.0f);

        if (mouseState.scrollWheelValue != lastMouseWheelVal)
        {
            const auto diff = static_cast<float>(mouseState.scrollWheelValue - lastMouseWheelVal);
            lastMouseWheelVal = mouseState.scrollWheelValue;
            // don't use the shift speed increment the increase in scrollWheelValue should already give a speed boost
            translate.z -= MOUSE_SCROLL_SPEED * elapsedSec * diff;
        }
        if (altIsPressed && mouseState.leftButton)
        {
            rotate.x = static_cast<float>(mouseLastX - mouseState.x) * 0.002f;
            rotate.y = static_cast<float>(mouseLastY - mouseState.y) * 0.002f;
        }


        // Check game pad
        /*if (padState.IsConnected())
        {
            rotate.x = -padState.thumbSticks.rightX * elapsedSec;
            rotate.y = -padState.thumbSticks.rightY * elapsedSec;

            translate.x = padState.thumbSticks.leftX * elapsedSec;
            translate.z = -padState.thumbSticks.leftY * elapsedSec;

            if (padState.IsLeftTriggerPressed())
            {
                translate.y = GAMEPAD_TRIGGER_SPEED * elapsedSec;
            }
            else if (padState.IsRightTriggerPressed())
            {
                translate.y -= GAMEPAD_TRIGGER_SPEED * elapsedSec;
            }
        }*/

        if (ctrlIsPressed)
        {
            if (keyState.W || keyState.Up) rotate.y += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.S || keyState.Down) rotate.y -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.A || keyState.Left) rotate.x += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.D || keyState.Right) rotate.x -= KEYBOARD_SPEED * speedIncr * elapsedSec;
        }
        else
        {
            if (keyState.W || keyState.Up) translate.z -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.S || keyState.Down) translate.z += KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.A || keyState.Left) translate.x -= KEYBOARD_SPEED * speedIncr * elapsedSec;
            if (keyState.D || keyState.Right) translate.x += KEYBOARD_SPEED * speedIncr * elapsedSec;
        }

        if (keyState.Q) translate.y += KEYBOARD_SPEED * speedIncr * elapsedSec;
        if (keyState.E) translate.y -= KEYBOARD_SPEED * speedIncr * elapsedSec;

        const glm::vec3 localDir = rotation * translate;
        params.translation += localDir * TRANSLATION_SPEED;
        params.polar += glm::radians(ROTATION_SPEED * rotate.x);
        params.azimuthal += glm::radians(ROTATION_SPEED * rotate.y);
    }

    // Updates camera view

    updateFromParams();

    mouseLastX = mouseState.x;
    mouseLastY = mouseState.y;
}

void ModuleCamera::moveAt(const glm::vec3& target)
{
    position = target;
    params.translation = target;
    glm::vec3 forward = -target;
    if (glm::dot(forward, forward) > 1e-8f)
    {
        forward = glm::normalize(forward);

        // Invert the rotation built in updateFromParams():
        float y = forward.y;
        if (y > 1.0f)  y = 1.0f;
        if (y < -1.0f) y = -1.0f;
        // question: does directx have specialized math functions for this or std is fine ?
        params.azimuthal = std::asin(y);
        params.polar     = std::atan2(-forward.x, -forward.z);
    }

    updateFromParams();

    lastTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void ModuleCamera::onResize(unsigned _width, unsigned _height)
{
    width = _width;
    height = _height;

    aspectRatio = static_cast<float>(width) / static_cast<float>(height);
}

glm::mat4 ModuleCamera::getPerspectiveProjection() const
{
    return glm::perspective(fov, aspectRatio, nearPlane, farPlane);
}

void ModuleCamera::updateFromParams()
{
    const glm::quat rotation_polar = glm::angleAxis(params.polar, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::quat rotation_azimuthal = glm::angleAxis(params.azimuthal, glm::vec3(1.0f, 0.0f, 0.0f));
    rotation = rotation_azimuthal * rotation_polar;
    position = params.translation;

    const glm::quat invRot = glm::inverse(rotation);

    viewMatrix = glm::mat4_cast(invRot);
    viewMatrix[3] = glm::vec4(invRot * (-position), 1.0f);

    camera = glm::mat4_cast(rotation);
    camera[3] = glm::vec4(position, 1.0f);
}
#endif
