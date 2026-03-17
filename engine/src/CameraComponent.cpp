#include "CameraComponent.h"
#include "GameObject.h"

namespace RealEngine {
    CameraComponent::CameraComponent() {}

    CameraComponent::~CameraComponent() {}

    void CameraComponent::Update() {
        // Sync camera position from the GameObject's Transform
        if (gameObject) {
            camera.SetPosition(gameObject->transform.GetWorldPosition());

            // Convert Transform quaternion rotation to yaw/pitch
            glm::vec3 euler = gameObject->transform.GetEulerAngles();
            camera.SetRotation(euler.y, euler.x); // yaw = Y rotation, pitch = X rotation
        }
        camera.Update();
    }
}
