#include "ResourceManager.h"
#include "Log.h"

namespace RealEngine {

    std::shared_ptr<Model> ResourceManager::LoadModel(const std::string& path) {
        auto it = models.find(path);
        if (it != models.end()) {
            return it->second;
        }

        auto model = std::make_shared<Model>(path.c_str());
        models[path] = model;
        RE_LOG_INFO("Loaded model: " + path);
        return model;
    }

    std::shared_ptr<Texture> ResourceManager::LoadTexture(const std::string& path) {
        auto it = textures.find(path);
        if (it != textures.end()) {
            return it->second;
        }

        auto texture = std::make_shared<Texture>(path);
        textures[path] = texture;
        return texture;
    }

    std::shared_ptr<Shader> ResourceManager::LoadShader(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc) {
        auto shader = std::make_shared<Shader>(vertexSrc, fragmentSrc);
        shaders[name] = shader;
        RE_LOG_INFO("Loaded shader: " + name);
        return shader;
    }

    std::shared_ptr<Shader> ResourceManager::GetShader(const std::string& name) const {
        auto it = shaders.find(name);
        if (it != shaders.end()) {
            return it->second;
        }
        return nullptr;
    }

    std::shared_ptr<Material> ResourceManager::CreateMaterial(const std::string& name) {
        auto material = std::make_shared<Material>(name);
        materials[name] = material;
        return material;
    }

    std::shared_ptr<Material> ResourceManager::GetMaterial(const std::string& name) const {
        auto it = materials.find(name);
        if (it != materials.end()) {
            return it->second;
        }
        return nullptr;
    }

    void ResourceManager::UnloadUnused() {
        // Remove resources that only have 1 reference (held by manager)
        for (auto it = models.begin(); it != models.end();) {
            if (it->second.use_count() == 1) {
                RE_LOG_DEBUG("Unloading unused model: " + it->first);
                it = models.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = textures.begin(); it != textures.end();) {
            if (it->second.use_count() == 1) {
                it = textures.erase(it);
            } else {
                ++it;
            }
        }
    }

    void ResourceManager::UnloadAll() {
        models.clear();
        textures.clear();
        shaders.clear();
        materials.clear();
        RE_LOG_INFO("All resources unloaded");
    }
}
