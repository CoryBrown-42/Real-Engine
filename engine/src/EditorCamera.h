#pragma once

#include "Camera.h"
#include "Input.h"
#include <glm/glm.hpp>

namespace RealEngine {

    class EditorCamera {
    public:
        EditorCamera();

        void Update(float deltaTime);

        Camera& GetCamera() { return camera; }
        const Camera& GetCamera() const { return camera; }

        // Settings
        float moveSpeed = 8.0f;
        float fastMoveSpeed = 24.0f;
        float lookSensitivity = 0.15f;
        float scrollSpeed = 3.0f;

        // Focus on a point
        void FocusOn(const glm::vec3& target);

        // Set whether we're in fly mode (right-click held)
        bool IsFlying() const { return isFlying; }

    private:
        Camera camera;
        bool isFlying = false;

        glm::vec3 position = glm::vec3(0.0f, 3.0f, 8.0f);
        float yaw = -90.0f;
        float pitch = -15.0f;
    };
}
