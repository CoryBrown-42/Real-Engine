#pragma once

#include <glm/glm.hpp>

namespace RealEngine {
    class Camera {
    public:
        Camera();
        ~Camera();

        void Update();

        // Set from external Transform
        void SetPosition(const glm::vec3& pos) { position = pos; }
        void SetRotation(float yawDeg, float pitchDeg) { yaw = yawDeg; pitch = pitchDeg; }
        void SetFOV(float fovDeg) { fov = fovDeg; }
        void SetAspectRatio(float ratio) { aspectRatio = ratio; }
        void SetClipPlanes(float nearP, float farP) { nearPlane = nearP; farPlane = farP; }

        const glm::mat4& GetViewMatrix() const { return viewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return projectionMatrix; }

        glm::vec3 GetPosition() const { return position; }
        glm::vec3 GetFront() const { return front; }
        glm::vec3 GetRight() const { return right; }
        glm::vec3 GetUp() const { return up; }
        float GetYaw() const { return yaw; }
        float GetPitch() const { return pitch; }
        float GetFOV() const { return fov; }

    private:
        glm::mat4 projectionMatrix;
        glm::mat4 viewMatrix;

        glm::vec3 position;
        glm::vec3 front;
        glm::vec3 up;
        glm::vec3 right;
        glm::vec3 worldUp;

        float yaw;
        float pitch;
        float fov;
        float aspectRatio;
        float nearPlane;
        float farPlane;
    };
}
