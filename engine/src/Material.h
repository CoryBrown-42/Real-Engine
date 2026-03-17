#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include "Texture.h"
#include "Shader.h"

namespace RealEngine {

    enum class MaterialType {
        Unlit,
        BlinnPhong,
        PBR
    };

    class Material {
    public:
        Material();
        Material(const std::string& name);
        ~Material() = default;

        void Apply(const Shader& shader) const;

        // Material name
        std::string name = "Default";
        MaterialType type = MaterialType::PBR;

        // PBR properties
        glm::vec3 albedo = glm::vec3(1.0f);
        float metallic = 0.0f;
        float roughness = 0.5f;
        float ao = 1.0f;

        // Blinn-Phong properties (fallback)
        glm::vec3 ambient = glm::vec3(0.1f);
        glm::vec3 diffuse = glm::vec3(0.8f);
        glm::vec3 specular = glm::vec3(1.0f);
        float shininess = 32.0f;

        // Common
        glm::vec4 color = glm::vec4(1.0f);
        float opacity = 1.0f;
        glm::vec2 tiling = glm::vec2(1.0f);
        glm::vec2 offset = glm::vec2(0.0f);

        // Textures
        std::shared_ptr<Texture> albedoMap;
        std::shared_ptr<Texture> normalMap;
        std::shared_ptr<Texture> metallicMap;
        std::shared_ptr<Texture> roughnessMap;
        std::shared_ptr<Texture> aoMap;
        std::shared_ptr<Texture> emissionMap;

        // Emission
        glm::vec3 emissionColor = glm::vec3(0.0f);
        float emissionStrength = 0.0f;

        // Rendering flags
        bool wireframe = false;
        bool doubleSided = false;
        bool transparent = false;
        bool castShadows = true;
        bool receiveShadows = true;
    };
}
