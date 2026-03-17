#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <vector>

namespace RealEngine {

    class Transform {
    public:
        Transform();

        // Local space
        glm::vec3 position = glm::vec3(0.0f);
        glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 scale = glm::vec3(1.0f);

        // Euler angles (degrees) - convenience
        void SetEulerAngles(const glm::vec3& eulerDegrees);
        glm::vec3 GetEulerAngles() const;

        // Matrix computation
        glm::mat4 GetLocalMatrix() const;
        glm::mat4 GetWorldMatrix() const;

        // World-space getters
        glm::vec3 GetWorldPosition() const;
        glm::quat GetWorldRotation() const;
        glm::vec3 GetWorldScale() const;

        // Direction vectors
        glm::vec3 GetForward() const;
        glm::vec3 GetRight() const;
        glm::vec3 GetUp() const;

        // Hierarchy
        void SetParent(Transform* parent);
        Transform* GetParent() const { return parent; }
        const std::vector<Transform*>& GetChildren() const { return children; }
        void AddChild(Transform* child);
        void RemoveChild(Transform* child);

        // Utilities
        void Translate(const glm::vec3& delta);
        void Rotate(const glm::vec3& eulerDegrees);
        void RotateAround(const glm::vec3& point, const glm::vec3& axis, float angleDegrees);
        void LookAt(const glm::vec3& target, const glm::vec3& worldUp = glm::vec3(0.0f, 1.0f, 0.0f));

        // Dirty flag for caching
        void SetDirty() { dirty = true; }
        bool IsDirty() const { return dirty; }

    private:
        Transform* parent = nullptr;
        std::vector<Transform*> children;
        mutable bool dirty = true;
        mutable glm::mat4 cachedWorldMatrix = glm::mat4(1.0f);

        void UpdateWorldMatrix() const;
    };
}
