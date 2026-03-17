#include "ShadowMap.h"
#include "ModelComponent.h"
#include "GameObject.h"
#include "Log.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace RealEngine {

    // Simple depth-only vertex shader
    static const char* depthVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 lightSpaceMatrix;
uniform mat4 model;

void main() {
    gl_Position = lightSpaceMatrix * model * vec4(aPos, 1.0);
}
)";

    // Minimal fragment shader (just writes depth)
    static const char* depthFS = R"(
#version 330 core
void main() {
    // gl_FragDepth is written automatically
}
)";

    ShadowMap::ShadowMap() {}

    ShadowMap::~ShadowMap() {
        if (depthFBO) glDeleteFramebuffers(1, &depthFBO);
        if (depthTexture) glDeleteTextures(1, &depthTexture);
    }

    void ShadowMap::Init(int res) {
        resolution = res;

        depthShader = Shader(depthVS, depthFS);

        // Create depth texture
        glGenTextures(1, &depthTexture);
        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution,
                     0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // PCF-friendly
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
        // Enable hardware comparison for PCF
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

        // Create FBO
        glGenFramebuffers(1, &depthFBO);
        glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            RE_LOG_ERROR("Shadow map framebuffer incomplete!");
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        RE_LOG_INFO("Shadow map initialized (" + std::to_string(resolution) + "x" + std::to_string(resolution) + ")");
    }

    void ShadowMap::SetResolution(int res) {
        if (res == resolution) return;
        resolution = res;

        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution,
                     0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }

    void ShadowMap::BeginShadowPass(const glm::vec3& lightDir, const glm::vec3& sceneCenter, float sceneRadius) {
        // Compute light-space matrix (orthographic projection from light's POV)
        glm::vec3 lightPos = sceneCenter - glm::normalize(lightDir) * sceneRadius * 2.0f;

        glm::mat4 lightView = glm::lookAt(lightPos, sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 lightProjection = glm::ortho(
            -sceneRadius, sceneRadius,
            -sceneRadius, sceneRadius,
            0.1f, sceneRadius * 4.0f
        );
        lightSpaceMatrix = lightProjection * lightView;

        // Bind shadow FBO  
        glViewport(0, 0, resolution, resolution);
        glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        // Cull front faces to reduce peter-panning
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);

        depthShader.Bind();
        depthShader.SetMat4("lightSpaceMatrix", lightSpaceMatrix);
    }

    void ShadowMap::RenderScene(const Scene& scene) {
        for (const auto& gameObject : scene.GetGameObjects()) {
            if (!gameObject->IsActive()) continue;
            auto modelComponent = gameObject->GetComponent<ModelComponent>();
            if (!modelComponent) continue;

            glm::mat4 modelMatrix = gameObject->transform.GetWorldMatrix();
            depthShader.SetMat4("model", modelMatrix);
            modelComponent->Draw();
        }
    }

    void ShadowMap::EndShadowPass() {
        depthShader.Unbind();

        // Reset cull mode
        glCullFace(GL_BACK);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}
