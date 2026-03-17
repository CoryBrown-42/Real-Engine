#include "EditorCamera.h"
#include "TimeManager.h"
#include <glm/gtc/matrix_transform.hpp>

namespace RealEngine {

    EditorCamera::EditorCamera() {
        camera.SetPosition(position);
        camera.SetRotation(yaw, pitch);
        camera.Update();
    }

    void EditorCamera::Update(float deltaTime) {
        auto& input = Input::GetInstance();

        // Right-click fly mode
        bool wasFlying = isFlying;
        isFlying = input.GetMouseButton(MouseButton::Right);

        if (isFlying) {
            // Mouse look
            glm::vec2 delta = input.GetMouseDelta();
            yaw += delta.x * lookSensitivity;
            pitch -= delta.y * lookSensitivity;
            pitch = glm::clamp(pitch, -89.0f, 89.0f);

            // WASD movement
            float speed = input.GetKey(KeyCode::LeftShift) ? fastMoveSpeed : moveSpeed;
            float velocity = speed * deltaTime;

            glm::vec3 forward = camera.GetFront();
            glm::vec3 right = camera.GetRight();
            glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

            if (input.GetKey(KeyCode::W)) position += forward * velocity;
            if (input.GetKey(KeyCode::S)) position -= forward * velocity;
            if (input.GetKey(KeyCode::A)) position -= right * velocity;
            if (input.GetKey(KeyCode::D)) position += right * velocity;
            if (input.GetKey(KeyCode::E) || input.GetKey(KeyCode::Space)) position += up * velocity;
            if (input.GetKey(KeyCode::Q)) position -= up * velocity;
        }

        // Scroll to move forward/backward regardless of fly mode
        float scroll = input.GetScrollDelta();
        if (scroll != 0.0f) {
            position += camera.GetFront() * scroll * scrollSpeed;
        }

        // Middle-click pan
        if (input.GetMouseButton(MouseButton::Middle)) {
            glm::vec2 delta = input.GetMouseDelta();
            float panSpeed = 0.01f;
            position -= camera.GetRight() * delta.x * panSpeed;
            position += camera.GetUp() * delta.y * panSpeed;
        }

        camera.SetPosition(position);
        camera.SetRotation(yaw, pitch);
        camera.Update();
    }

    void EditorCamera::FocusOn(const glm::vec3& target) {
        glm::vec3 direction = target - position;
        float distance = glm::length(direction);
        if (distance < 0.01f) return;

        direction = glm::normalize(direction);
        position = target - direction * glm::clamp(distance, 3.0f, 15.0f);

        // Calculate yaw and pitch from direction
        pitch = glm::degrees(asin(direction.y));
        yaw = glm::degrees(atan2(direction.z, direction.x));

        camera.SetPosition(position);
        camera.SetRotation(yaw, pitch);
        camera.Update();
    }
}
