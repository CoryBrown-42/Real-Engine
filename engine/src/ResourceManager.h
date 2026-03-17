#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include "Model.h"
#include "Texture.h"
#include "Shader.h"
#include "Material.h"

namespace RealEngine {

    class ResourceManager {
    public:
        static ResourceManager& GetInstance() {
            static ResourceManager instance;
            return instance;
        }

        // Model loading with caching
        std::shared_ptr<Model> LoadModel(const std::string& path);
        
        // Texture loading with caching
        std::shared_ptr<Texture> LoadTexture(const std::string& path);
        
        // Shader management
        std::shared_ptr<Shader> LoadShader(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc);
        std::shared_ptr<Shader> GetShader(const std::string& name) const;

        // Material management
        std::shared_ptr<Material> CreateMaterial(const std::string& name);
        std::shared_ptr<Material> GetMaterial(const std::string& name) const;

        // Resource statistics
        size_t GetModelCount() const { return models.size(); }
        size_t GetTextureCount() const { return textures.size(); }
        size_t GetShaderCount() const { return shaders.size(); }
        size_t GetMaterialCount() const { return materials.size(); }

        // Cleanup
        void UnloadUnused();
        void UnloadAll();

    private:
        ResourceManager() = default;
        ~ResourceManager() = default;

        std::unordered_map<std::string, std::shared_ptr<Model>> models;
        std::unordered_map<std::string, std::shared_ptr<Texture>> textures;
        std::unordered_map<std::string, std::shared_ptr<Shader>> shaders;
        std::unordered_map<std::string, std::shared_ptr<Material>> materials;
    };
}
