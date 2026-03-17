#pragma once

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include "GameObject.h"

namespace RealEngine {
    class Scene {
    public:
        Scene();
        Scene(const std::string& name);
        ~Scene();

        // Object management
        void AddGameObject(std::shared_ptr<GameObject> gameObject);
        void RemoveGameObject(std::shared_ptr<GameObject> gameObject);
        std::shared_ptr<GameObject> FindByName(const std::string& name) const;
        std::shared_ptr<GameObject> FindByUUID(uint64_t uuid) const;
        std::vector<std::shared_ptr<GameObject>> FindByTag(const std::string& tag) const;

        // Lifecycle
        void Start();
        void Update();
        void FixedUpdate();
        void LateUpdate();
        void OnDestroy();

        const std::vector<std::shared_ptr<GameObject>>& GetGameObjects() const { return gameObjects; }

        // Scene metadata
        std::string name = "Untitled Scene";
        std::string filePath;
        bool isDirty = false;

    private:
        std::vector<std::shared_ptr<GameObject>> gameObjects;
        std::vector<std::shared_ptr<GameObject>> pendingAdd;
        std::vector<std::shared_ptr<GameObject>> pendingRemove;
        bool isUpdating = false;
        bool hasStarted = false;
    };
}
