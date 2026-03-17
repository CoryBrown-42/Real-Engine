#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

namespace RealEngine {
    Camera::Camera()
        : position(0.0f, 0.0f, 3.0f),
        front(0.0f, 0.0f, -1.0f),
        up(0.0f, 1.0f, 0.0f),
        worldUp(0.0f, 1.0f, 0.0f),
        yaw(-90.0f),
        pitch(0.0f),
        fov(45.0f),
        aspectRatio(1280.0f / 720.0f),
        nearPlane(0.1f),
        farPlane(1000.0f) {
        Update();
    }

    Camera::~Camera() {}

    void Camera::Update() {
        glm::vec3 newFront;
        newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        newFront.y = sin(glm::radians(pitch));
        newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(newFront);

        right = glm::normalize(glm::cross(front, worldUp));
        up = glm::normalize(glm::cross(right, front));

        viewMatrix = glm::lookAt(position, position + front, up);
        projectionMatrix = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
    }
}
