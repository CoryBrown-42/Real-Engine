#include "GameObject.h"
#include "Component.h"

namespace RealEngine {
    GameObject::GameObject() {
    }

    GameObject::GameObject(const std::string& name) : name(name) {
    }

    GameObject::~GameObject() {
        OnDestroy();
    }

    void GameObject::AddComponent(std::shared_ptr<Component> component) {
        components.push_back(component);
        component->gameObject = this;
        component->Awake();
    }

    void GameObject::RemoveComponent(std::shared_ptr<Component> component) {
        component->OnDestroy();
        components.erase(
            std::remove(components.begin(), components.end(), component),
            components.end()
        );
    }

    void GameObject::Start() {
        for (const auto& component : components) {
            if (component->IsEnabled() && !component->started) {
                component->Start();
                component->started = true;
            }
        }
        for (const auto& child : children) {
            child->Start();
        }
    }

    void GameObject::Update() {
        if (!isActive) return;
        for (const auto& component : components) {
            if (component->IsEnabled()) {
                if (!component->started) {
                    component->Start();
                    component->started = true;
                }
                component->Update();
            }
        }
        for (const auto& child : children) {
            child->Update();
        }
    }

    void GameObject::FixedUpdate() {
        if (!isActive) return;
        for (const auto& component : components) {
            if (component->IsEnabled()) {
                component->FixedUpdate();
            }
        }
        for (const auto& child : children) {
            child->FixedUpdate();
        }
    }

    void GameObject::LateUpdate() {
        if (!isActive) return;
        for (const auto& component : components) {
            if (component->IsEnabled()) {
                component->LateUpdate();
            }
        }
        for (const auto& child : children) {
            child->LateUpdate();
        }
    }

    void GameObject::OnDestroy() {
        for (const auto& component : components) {
            component->OnDestroy();
        }
    }

    void GameObject::SetParent(std::shared_ptr<GameObject> parent) {
        auto currentParent = parentObj.lock();
        if (currentParent) {
            currentParent->RemoveChild(shared_from_this());
        }
        parentObj = parent;
        if (parent) {
            parent->AddChild(shared_from_this());
            transform.SetParent(&parent->transform);
        } else {
            transform.SetParent(nullptr);
        }
    }

    void GameObject::AddChild(std::shared_ptr<GameObject> child) {
        if (std::find(children.begin(), children.end(), child) == children.end()) {
            children.push_back(child);
        }
    }

    void GameObject::RemoveChild(std::shared_ptr<GameObject> child) {
        children.erase(std::remove(children.begin(), children.end(), child), children.end());
    }

    void GameObject::SetActive(bool active) {
        isActive = active;
        for (const auto& component : components) {
            if (active) component->OnEnable();
            else component->OnDisable();
        }
    }

    bool GameObject::IsActiveInHierarchy() const {
        if (!isActive) return false;
        auto parent = parentObj.lock();
        if (parent) return parent->IsActiveInHierarchy();
        return true;
    }
}
