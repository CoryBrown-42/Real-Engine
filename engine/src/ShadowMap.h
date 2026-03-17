#pragma once

#include "Camera.h"
#include "Scene.h"
#include "Shader.h"
#include <glm/glm.hpp>

namespace RealEngine {

    class ShadowMap {
    public:
        ShadowMap();
        ~ShadowMap();

        void Init(int resolution = 2048);
        void BeginShadowPass(const glm::vec3& lightDir, const glm::vec3& sceneCenter, float sceneRadius);
        void EndShadowPass();

        void RenderScene(const Scene& scene);

        unsigned int GetDepthTexture() const { return depthTexture; }
        const glm::mat4& GetLightSpaceMatrix() const { return lightSpaceMatrix; }

        int GetResolution() const { return resolution; }
        void SetResolution(int res);

        // Shadow parameters
        float bias = 0.005f;
        float normalBias = 0.02f;
        bool softShadows = true;

    private:
        unsigned int depthFBO = 0;
        unsigned int depthTexture = 0;
        int resolution = 2048;

        Shader depthShader;
        glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);
    };
}
