#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <memory>
#include <string>
#include <algorithm>

#include "Transform.h"
#include "UUID.h"

namespace RealEngine {
    class Component;
    class Scene;

    class GameObject : public std::enable_shared_from_this<GameObject> {
    public:
        GameObject();
        GameObject(const std::string& name);
        ~GameObject();

        // Component management
        void AddComponent(std::shared_ptr<Component> component);
        void RemoveComponent(std::shared_ptr<Component> component);

        template<typename T>
        std::shared_ptr<T> GetComponent() const {
            for (const auto& component : components) {
                std::shared_ptr<T> casted = std::dynamic_pointer_cast<T>(component);
                if (casted) {
                    return casted;
                }
            }
            return nullptr;
        }

        template<typename T>
        std::vector<std::shared_ptr<T>> GetComponents() const {
            std::vector<std::shared_ptr<T>> result;
            for (const auto& component : components) {
                std::shared_ptr<T> casted = std::dynamic_pointer_cast<T>(component);
                if (casted) {
                    result.push_back(casted);
                }
            }
            return result;
        }

        template<typename T>
        bool HasComponent() const {
            return GetComponent<T>() != nullptr;
        }

        const std::vector<std::shared_ptr<Component>>& GetAllComponents() const { return components; }

        // Lifecycle
        void Start();
        void Update();
        void FixedUpdate();
        void LateUpdate();
        void OnDestroy();

        // Hierarchy
        void SetParent(std::shared_ptr<GameObject> parent);
        std::shared_ptr<GameObject> GetParent() const { return parentObj.lock(); }
        const std::vector<std::shared_ptr<GameObject>>& GetChildren() const { return children; }
        void AddChild(std::shared_ptr<GameObject> child);
        void RemoveChild(std::shared_ptr<GameObject> child);

        // Enable/Disable
        void SetActive(bool active);
        bool IsActive() const { return isActive; }
        bool IsActiveInHierarchy() const;

        // Public data
        Transform transform;
        std::string name = "GameObject";
        std::string tag = "Untagged";
        int layer = 0;
        UUID uuid;
        bool isStatic = false;

        // Legacy compatibility - returns world matrix from Transform
        glm::mat4 GetTransformMatrix() const { return transform.GetWorldMatrix(); }

        Scene* scene = nullptr;

    private:
        std::vector<std::shared_ptr<Component>> components;
        std::vector<std::shared_ptr<GameObject>> children;
        std::weak_ptr<GameObject> parentObj;
        bool isActive = true;
    };
}
