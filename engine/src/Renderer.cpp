#include "Renderer.h"
#include "ModelComponent.h"
#include "GameObject.h"
#include "LightComponent.h"
#include "Log.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

namespace RealEngine {

    // ==================== Blinn-Phong Vertex Shader (with shadow) ====================
    static const char* blinnPhongVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceMatrix;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec4 FragPosLightSpace;

void main() {
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = normalMatrix * aNormal;
    TexCoords = aTexCoords;
    FragPosLightSpace = lightSpaceMatrix * worldPos;
    gl_Position = projection * view * worldPos;
}
)";

    // ==================== Blinn-Phong Fragment Shader (with shadow) ====================
    static const char* blinnPhongFS = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 FragPosLightSpace;

// Camera
uniform vec3 viewPos;

// Material
uniform vec3 objectColor;
uniform float objectShininess;
uniform float objectMetallic;

// Lights (up to 8)
#define MAX_LIGHTS 8
struct Light {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};
uniform Light lights[MAX_LIGHTS];
uniform int numLights;

// Ambient
uniform vec3 ambientColor;
uniform float ambientStrength;

// Shadows
uniform sampler2DShadow shadowMap;
uniform bool shadowsEnabled;
uniform float shadowBias;
uniform bool softShadows;

float CalcShadow(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir) {
    if (!shadowsEnabled) return 0.0;

    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0)
        return 0.0;

    // Slope-scaled bias
    float cosTheta = max(dot(normal, lightDir), 0.0);
    float adjustedBias = max(shadowBias * (1.0 - cosTheta), shadowBias * 0.1);

    float shadow = 0.0;
    float refDepth = projCoords.z - adjustedBias;

    if (softShadows) {
        // PCF with 3x3 kernel
        vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
        for (int x = -1; x <= 1; x++) {
            for (int y = -1; y <= 1; y++) {
                vec2 offset = vec2(float(x), float(y)) * texelSize;
                shadow += 1.0 - texture(shadowMap, vec3(projCoords.xy + offset, refDepth));
            }
        }
        shadow /= 9.0;
    } else {
        shadow = 1.0 - texture(shadowMap, vec3(projCoords.xy, refDepth));
    }

    return shadow;
}

void main() {
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Ambient
    vec3 ambient = ambientColor * ambientStrength;

    vec3 totalDiffuse = vec3(0.0);
    vec3 totalSpecular = vec3(0.0);

    for (int i = 0; i < numLights && i < MAX_LIGHTS; i++) {
        vec3 lightDir = normalize(lights[i].position - FragPos);
        float dist = length(lights[i].position - FragPos);

        // Attenuation
        float attenuation = 1.0 / (lights[i].constant + lights[i].linear * dist +
                                     lights[i].quadratic * dist * dist);

        // Diffuse (Lambertian)
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * lights[i].color * lights[i].intensity * attenuation;

        // Specular (Blinn-Phong)
        vec3 halfDir = normalize(lightDir + viewDir);
        float spec = pow(max(dot(norm, halfDir), 0.0), objectShininess);
        vec3 specular = spec * lights[i].color * lights[i].intensity * attenuation;

        // Apply shadow to the first light (directional/primary)
        if (i == 0) {
            float shadow = CalcShadow(FragPosLightSpace, norm, lightDir);
            diffuse *= (1.0 - shadow);
            specular *= (1.0 - shadow);
        }

        totalDiffuse += diffuse;
        totalSpecular += specular * mix(vec3(1.0), objectColor, objectMetallic);
    }

    vec3 result = (ambient + totalDiffuse) * objectColor + totalSpecular;

    // Simple tone mapping (Reinhard)
    result = result / (result + vec3(1.0));

    // Gamma correction
    result = pow(result, vec3(1.0 / 2.2));

    FragColor = vec4(result, 1.0);
}
)";

    Renderer::Renderer() {}
    Renderer::~Renderer() {}

    void Renderer::Init() {
        objectShader = Shader(blinnPhongVS, blinnPhongFS);
        shadowMap.Init(2048);
        RE_LOG_INFO("Renderer initialized with Blinn-Phong shader + shadow mapping");
    }

    void Renderer::SetupLighting(const Scene& scene, const Shader& shader) {
        int lightIndex = 0;

        for (const auto& gameObject : scene.GetGameObjects()) {
            if (!gameObject->IsActive()) continue;
            auto lightComp = gameObject->GetComponent<LightComponent>();
            if (!lightComp || !lightComp->IsEnabled()) continue;
            if (lightIndex >= 8) break;

            glm::vec3 lightPos = gameObject->transform.GetWorldPosition();
            std::string prefix = "lights[" + std::to_string(lightIndex) + "].";

            shader.SetVec3(prefix + "position", lightPos);
            shader.SetVec3(prefix + "color", lightComp->GetColor());
            shader.SetFloat(prefix + "intensity", lightComp->GetIntensity());
            shader.SetFloat(prefix + "constant", 1.0f);
            shader.SetFloat(prefix + "linear", 0.09f);
            shader.SetFloat(prefix + "quadratic", 0.032f);

            lightIndex++;
        }

        shader.SetInt("numLights", lightIndex);

        // Scene ambient light
        shader.SetVec3("ambientColor", glm::vec3(0.6f, 0.65f, 0.8f));
        shader.SetFloat("ambientStrength", 0.15f);
    }

    void Renderer::Draw(const Scene& scene, const Camera& camera) {
        stats = {}; // Reset stats

        // Find the primary light for shadow mapping
        glm::vec3 primaryLightDir(0.4f, -0.8f, 0.3f); // default
        for (const auto& gameObject : scene.GetGameObjects()) {
            if (!gameObject->IsActive()) continue;
            auto lightComp = gameObject->GetComponent<LightComponent>();
            if (lightComp && lightComp->IsEnabled()) {
                // Use the first light's position as direction (treat as directional from that position)
                primaryLightDir = -glm::normalize(gameObject->transform.GetWorldPosition());
                break;
            }
        }

        // === Shadow Pass ===
        if (shadowsEnabled) {
            shadowMap.BeginShadowPass(primaryLightDir, glm::vec3(0.0f), 20.0f);
            shadowMap.RenderScene(scene);
            shadowMap.EndShadowPass();
            stats.shadowDrawCalls = stats.drawCalls; // Count shadow draw calls
        }

        // Restore the viewport that was set before we were called
        // (The framebuffer was already bound by Engine.cpp before calling us)

        if (wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        objectShader.Bind();

        // Camera matrices
        objectShader.SetMat4("view", camera.GetViewMatrix());
        objectShader.SetMat4("projection", camera.GetProjectionMatrix());
        objectShader.SetVec3("viewPos", camera.GetPosition());

        // Light-space matrix for shadows
        objectShader.SetMat4("lightSpaceMatrix", shadowMap.GetLightSpaceMatrix());

        // Shadow uniforms
        objectShader.SetBool("shadowsEnabled", shadowsEnabled);
        objectShader.SetFloat("shadowBias", shadowMap.bias);
        objectShader.SetBool("softShadows", shadowMap.softShadows);

        // Bind shadow map to texture unit 7
        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_2D, shadowMap.GetDepthTexture());
        objectShader.SetInt("shadowMap", 7);

        // Setup all lights
        SetupLighting(scene, objectShader);

        // Draw all objects with model components
        for (const auto& gameObject : scene.GetGameObjects()) {
            if (!gameObject->IsActive()) continue;
            auto modelComponent = gameObject->GetComponent<ModelComponent>();
            if (!modelComponent) continue;

            glm::mat4 modelMatrix = gameObject->transform.GetWorldMatrix();
            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(modelMatrix)));

            objectShader.SetMat4("model", modelMatrix);
            objectShader.SetMat3("normalMatrix", normalMatrix);

            // Material properties (per object)
            objectShader.SetVec3("objectColor", glm::vec3(0.8f, 0.8f, 0.85f));
            objectShader.SetFloat("objectShininess", 64.0f);
            objectShader.SetFloat("objectMetallic", 0.1f);

            modelComponent->Draw();

            stats.drawCalls++;
            stats.gameObjects++;
        }

        objectShader.Unbind();

        // Reset polygon mode
        if (wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
    }
}
