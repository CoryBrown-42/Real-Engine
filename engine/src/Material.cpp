#include "Material.h"
#include <glad/gl.h>

namespace RealEngine {

    Material::Material() {}

    Material::Material(const std::string& name) : name(name) {}

    void Material::Apply(const Shader& shader) const {
        shader.SetVec4("material.color", color);
        shader.SetFloat("material.opacity", opacity);
        shader.SetVec2("material.tiling", tiling);
        shader.SetVec2("material.offset", offset);

        if (type == MaterialType::PBR) {
            shader.SetVec3("material.albedo", albedo);
            shader.SetFloat("material.metallic", metallic);
            shader.SetFloat("material.roughness", roughness);
            shader.SetFloat("material.ao", ao);

            // Bind textures
            if (albedoMap) {
                albedoMap->Bind(0);
                shader.SetInt("material.albedoMap", 0);
                shader.SetBool("material.hasAlbedoMap", true);
            } else {
                shader.SetBool("material.hasAlbedoMap", false);
            }

            if (normalMap) {
                normalMap->Bind(1);
                shader.SetInt("material.normalMap", 1);
                shader.SetBool("material.hasNormalMap", true);
            } else {
                shader.SetBool("material.hasNormalMap", false);
            }

            if (metallicMap) {
                metallicMap->Bind(2);
                shader.SetInt("material.metallicMap", 2);
                shader.SetBool("material.hasMetallicMap", true);
            } else {
                shader.SetBool("material.hasMetallicMap", false);
            }

            if (roughnessMap) {
                roughnessMap->Bind(3);
                shader.SetInt("material.roughnessMap", 3);
                shader.SetBool("material.hasRoughnessMap", true);
            } else {
                shader.SetBool("material.hasRoughnessMap", false);
            }

            if (aoMap) {
                aoMap->Bind(4);
                shader.SetInt("material.aoMap", 4);
                shader.SetBool("material.hasAoMap", true);
            } else {
                shader.SetBool("material.hasAoMap", false);
            }
        } else if (type == MaterialType::BlinnPhong) {
            shader.SetVec3("material.ambient", ambient);
            shader.SetVec3("material.diffuse", diffuse);
            shader.SetVec3("material.specular", specular);
            shader.SetFloat("material.shininess", shininess);
        }

        // Emission
        shader.SetVec3("material.emissionColor", emissionColor);
        shader.SetFloat("material.emissionStrength", emissionStrength);

        // Rendering state
        if (wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }
        if (doubleSided) {
            glDisable(GL_CULL_FACE);
        }
        if (transparent) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
    }
}
