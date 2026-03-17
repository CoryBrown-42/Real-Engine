#include "SceneSerializer.h"
#include "ModelComponent.h"
#include "LightComponent.h"
#include "CameraComponent.h"
#include "Rigidbody.h"
#include "ParticleSystem.h"
#include "Log.h"

#include <fstream>
#include <sstream>
#include <iomanip>

namespace RealEngine {

    SceneSerializer::SceneSerializer(Scene* scene) : scene(scene) {}

    // ===== Simple JSON-like serialization (no external dependency) =====

    static std::string Indent(int level) {
        return std::string(level * 2, ' ');
    }

    static std::string QuoteStr(const std::string& s) {
        return "\"" + s + "\"";
    }

    static std::string Vec3ToJson(const glm::vec3& v) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(4);
        ss << "[" << v.x << ", " << v.y << ", " << v.z << "]";
        return ss.str();
    }

    static std::string Vec4ToJson(const glm::vec4& v) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(4);
        ss << "[" << v.x << ", " << v.y << ", " << v.z << ", " << v.w << "]";
        return ss.str();
    }

    static std::string QuatToJson(const glm::quat& q) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(6);
        ss << "[" << q.w << ", " << q.x << ", " << q.y << ", " << q.z << "]";
        return ss.str();
    }

    std::string SceneSerializer::SerializeTransform(const Transform& t) {
        std::ostringstream ss;
        ss << "{\n";
        ss << Indent(4) << "\"position\": " << Vec3ToJson(t.position) << ",\n";
        ss << Indent(4) << "\"rotation\": " << QuatToJson(t.rotation) << ",\n";
        ss << Indent(4) << "\"scale\": " << Vec3ToJson(t.scale) << "\n";
        ss << Indent(3) << "}";
        return ss.str();
    }

    std::string SceneSerializer::SerializeComponent(const std::shared_ptr<Component>& component) {
        std::ostringstream ss;

        auto modelComp = std::dynamic_pointer_cast<ModelComponent>(component);
        if (modelComp) {
            ss << Indent(4) << "{\n";
            ss << Indent(5) << "\"type\": \"ModelComponent\",\n";
            ss << Indent(5) << "\"enabled\": " << (component->IsEnabled() ? "true" : "false") << "\n";
            ss << Indent(4) << "}";
            return ss.str();
        }

        auto lightComp = std::dynamic_pointer_cast<LightComponent>(component);
        if (lightComp) {
            ss << Indent(4) << "{\n";
            ss << Indent(5) << "\"type\": \"LightComponent\",\n";
            ss << Indent(5) << "\"color\": " << Vec3ToJson(lightComp->GetColor()) << ",\n";
            ss << Indent(5) << "\"intensity\": " << lightComp->GetIntensity() << ",\n";
            ss << Indent(5) << "\"enabled\": " << (component->IsEnabled() ? "true" : "false") << "\n";
            ss << Indent(4) << "}";
            return ss.str();
        }

        auto camComp = std::dynamic_pointer_cast<CameraComponent>(component);
        if (camComp) {
            ss << Indent(4) << "{\n";
            ss << Indent(5) << "\"type\": \"CameraComponent\",\n";
            ss << Indent(5) << "\"enabled\": " << (component->IsEnabled() ? "true" : "false") << "\n";
            ss << Indent(4) << "}";
            return ss.str();
        }

        auto particleSys = std::dynamic_pointer_cast<ParticleSystem>(component);
        if (particleSys) {
            ss << Indent(4) << "{\n";
            ss << Indent(5) << "\"type\": \"ParticleSystem\",\n";
            ss << Indent(5) << "\"emissionRate\": " << particleSys->settings.emissionRate << ",\n";
            ss << Indent(5) << "\"maxParticles\": " << particleSys->settings.maxParticles << ",\n";
            ss << Indent(5) << "\"enabled\": " << (component->IsEnabled() ? "true" : "false") << "\n";
            ss << Indent(4) << "}";
            return ss.str();
        }

        // Generic fallback
        ss << Indent(4) << "{\n";
        ss << Indent(5) << "\"type\": " << QuoteStr(component->GetTypeName()) << ",\n";
        ss << Indent(5) << "\"enabled\": " << (component->IsEnabled() ? "true" : "false") << "\n";
        ss << Indent(4) << "}";
        return ss.str();
    }

    std::string SceneSerializer::SerializeGameObject(const std::shared_ptr<GameObject>& go) {
        std::ostringstream ss;
        ss << Indent(2) << "{\n";
        ss << Indent(3) << "\"uuid\": " << QuoteStr(go->uuid.ToString()) << ",\n";
        ss << Indent(3) << "\"name\": " << QuoteStr(go->name) << ",\n";
        ss << Indent(3) << "\"tag\": " << QuoteStr(go->tag) << ",\n";
        ss << Indent(3) << "\"layer\": " << go->layer << ",\n";
        ss << Indent(3) << "\"active\": " << (go->IsActive() ? "true" : "false") << ",\n";
        ss << Indent(3) << "\"static\": " << (go->isStatic ? "true" : "false") << ",\n";
        ss << Indent(3) << "\"transform\": " << SerializeTransform(go->transform) << ",\n";

        // Components
        ss << Indent(3) << "\"components\": [\n";
        const auto& components = go->GetAllComponents();
        for (size_t i = 0; i < components.size(); i++) {
            ss << SerializeComponent(components[i]);
            if (i < components.size() - 1) ss << ",";
            ss << "\n";
        }
        ss << Indent(3) << "]\n";
        ss << Indent(2) << "}";
        return ss.str();
    }

    bool SceneSerializer::Serialize(const std::string& filepath) {
        std::string data = SerializeToString();
        if (data.empty()) return false;

        std::ofstream file(filepath);
        if (!file.is_open()) {
            RE_LOG_ERROR("Failed to open file for serialization: " + filepath);
            return false;
        }
        file << data;
        file.close();

        scene->filePath = filepath;
        scene->isDirty = false;
        RE_LOG_INFO("Scene saved to: " + filepath);
        return true;
    }

    std::string SceneSerializer::SerializeToString() {
        if (!scene) return "";

        std::ostringstream ss;
        ss << "{\n";
        ss << Indent(1) << "\"scene\": " << QuoteStr(scene->name) << ",\n";
        ss << Indent(1) << "\"gameObjects\": [\n";

        const auto& objects = scene->GetGameObjects();
        for (size_t i = 0; i < objects.size(); i++) {
            ss << SerializeGameObject(objects[i]);
            if (i < objects.size() - 1) ss << ",";
            ss << "\n";
        }

        ss << Indent(1) << "]\n";
        ss << "}\n";
        return ss.str();
    }

    bool SceneSerializer::Deserialize(const std::string& filepath) {
        std::ifstream file(filepath);
        if (!file.is_open()) {
            RE_LOG_ERROR("Failed to open scene file: " + filepath);
            return false;
        }

        std::stringstream ss;
        ss << file.rdbuf();
        file.close();

        bool result = DeserializeFromString(ss.str());
        if (result) {
            scene->filePath = filepath;
            scene->isDirty = false;
            RE_LOG_INFO("Scene loaded from: " + filepath);
        }
        return result;
    }

    bool SceneSerializer::DeserializeFromString(const std::string& data) {
        // TODO: Implement JSON parser for deserialization
        // For now, this is a stub that would need a proper JSON library (like nlohmann/json)
        // or a custom minimal parser
        RE_LOG_WARN("Scene deserialization not yet implemented (need JSON parser)");
        return false;
    }
}
