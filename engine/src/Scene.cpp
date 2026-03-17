#include "Scene.h"
#include "Log.h"

namespace RealEngine {
    Scene::Scene() {}

    Scene::Scene(const std::string& name) : name(name) {}

    Scene::~Scene() {
        OnDestroy();
    }

    void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject) {
        gameObject->scene = this;
        if (isUpdating) {
            pendingAdd.push_back(gameObject);
        } else {
            gameObjects.push_back(gameObject);
            if (hasStarted) {
                gameObject->Start();
            }
        }
        isDirty = true;
    }

    void Scene::RemoveGameObject(std::shared_ptr<GameObject> gameObject) {
        if (isUpdating) {
            pendingRemove.push_back(gameObject);
        } else {
            gameObject->OnDestroy();
            gameObjects.erase(
                std::remove(gameObjects.begin(), gameObjects.end(), gameObject),
                gameObjects.end());
        }
        isDirty = true;
    }

    std::shared_ptr<GameObject> Scene::FindByName(const std::string& searchName) const {
        for (const auto& go : gameObjects) {
            if (go->name == searchName) return go;
        }
        return nullptr;
    }

    std::shared_ptr<GameObject> Scene::FindByUUID(uint64_t uuid) const {
        for (const auto& go : gameObjects) {
            if (go->uuid.GetValue() == uuid) return go;
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<GameObject>> Scene::FindByTag(const std::string& searchTag) const {
        std::vector<std::shared_ptr<GameObject>> result;
        for (const auto& go : gameObjects) {
            if (go->tag == searchTag) result.push_back(go);
        }
        return result;
    }

    void Scene::Start() {
        hasStarted = true;
        for (const auto& gameObject : gameObjects) {
            gameObject->Start();
        }
    }

    void Scene::Update() {
        isUpdating = true;
        for (const auto& gameObject : gameObjects) {
            gameObject->Update();
        }
        isUpdating = false;

        // Process pending additions/removals
        for (auto& go : pendingAdd) {
            gameObjects.push_back(go);
            if (hasStarted) go->Start();
        }
        pendingAdd.clear();

        for (auto& go : pendingRemove) {
            go->OnDestroy();
            gameObjects.erase(
                std::remove(gameObjects.begin(), gameObjects.end(), go),
                gameObjects.end());
        }
        pendingRemove.clear();
    }

    void Scene::FixedUpdate() {
        for (const auto& gameObject : gameObjects) {
            gameObject->FixedUpdate();
        }
    }

    void Scene::LateUpdate() {
        for (const auto& gameObject : gameObjects) {
            gameObject->LateUpdate();
        }
    }

    void Scene::OnDestroy() {
        for (const auto& gameObject : gameObjects) {
            gameObject->OnDestroy();
        }
    }
}
