#include "Transform.h"
#include <algorithm>

namespace RealEngine {

    Transform::Transform() {}

    void Transform::SetEulerAngles(const glm::vec3& eulerDegrees) {
        rotation = glm::quat(glm::radians(eulerDegrees));
        dirty = true;
    }

    glm::vec3 Transform::GetEulerAngles() const {
        return glm::degrees(glm::eulerAngles(rotation));
    }

    glm::mat4 Transform::GetLocalMatrix() const {
        glm::mat4 mat = glm::translate(glm::mat4(1.0f), position);
        mat *= glm::toMat4(rotation);
        mat = glm::scale(mat, scale);
        return mat;
    }

    glm::mat4 Transform::GetWorldMatrix() const {
        if (dirty) {
            UpdateWorldMatrix();
            dirty = false;
        }
        return cachedWorldMatrix;
    }

    void Transform::UpdateWorldMatrix() const {
        cachedWorldMatrix = GetLocalMatrix();
        if (parent) {
            cachedWorldMatrix = parent->GetWorldMatrix() * cachedWorldMatrix;
        }
    }

    glm::vec3 Transform::GetWorldPosition() const {
        return glm::vec3(GetWorldMatrix()[3]);
    }

    glm::quat Transform::GetWorldRotation() const {
        if (parent) {
            return parent->GetWorldRotation() * rotation;
        }
        return rotation;
    }

    glm::vec3 Transform::GetWorldScale() const {
        if (parent) {
            glm::vec3 parentScale = parent->GetWorldScale();
            return parentScale * scale;
        }
        return scale;
    }

    glm::vec3 Transform::GetForward() const {
        return glm::normalize(GetWorldRotation() * glm::vec3(0.0f, 0.0f, -1.0f));
    }

    glm::vec3 Transform::GetRight() const {
        return glm::normalize(GetWorldRotation() * glm::vec3(1.0f, 0.0f, 0.0f));
    }

    glm::vec3 Transform::GetUp() const {
        return glm::normalize(GetWorldRotation() * glm::vec3(0.0f, 1.0f, 0.0f));
    }

    void Transform::SetParent(Transform* newParent) {
        if (parent) {
            parent->RemoveChild(this);
        }
        parent = newParent;
        if (parent) {
            parent->AddChild(this);
        }
        dirty = true;
    }

    void Transform::AddChild(Transform* child) {
        if (std::find(children.begin(), children.end(), child) == children.end()) {
            children.push_back(child);
        }
    }

    void Transform::RemoveChild(Transform* child) {
        children.erase(std::remove(children.begin(), children.end(), child), children.end());
    }

    void Transform::Translate(const glm::vec3& delta) {
        position += delta;
        dirty = true;
    }

    void Transform::Rotate(const glm::vec3& eulerDegrees) {
        glm::quat rot = glm::quat(glm::radians(eulerDegrees));
        rotation = rot * rotation;
        dirty = true;
    }

    void Transform::RotateAround(const glm::vec3& point, const glm::vec3& axis, float angleDegrees) {
        glm::quat rot = glm::angleAxis(glm::radians(angleDegrees), glm::normalize(axis));
        position = rot * (position - point) + point;
        rotation = rot * rotation;
        dirty = true;
    }

    void Transform::LookAt(const glm::vec3& target, const glm::vec3& worldUp) {
        glm::vec3 direction = glm::normalize(target - GetWorldPosition());
        rotation = glm::quatLookAt(direction, worldUp);
        dirty = true;
    }
}
