#pragma once

#include <string>
#include "Scene.h"

namespace RealEngine {

    class SceneSerializer {
    public:
        SceneSerializer(Scene* scene);

        // Save/Load as custom JSON format
        bool Serialize(const std::string& filepath);
        bool Deserialize(const std::string& filepath);

        // In-memory serialization (for undo/redo snapshots)
        std::string SerializeToString();
        bool DeserializeFromString(const std::string& data);

    private:
        Scene* scene;

        // Helpers
        std::string SerializeGameObject(const std::shared_ptr<GameObject>& go);
        std::string SerializeTransform(const Transform& transform);
        std::string SerializeComponent(const std::shared_ptr<Component>& component);
    };
}
