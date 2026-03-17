#pragma once

#include "Camera.h"
#include "Scene.h"
#include "Shader.h"
#include "ShadowMap.h"
#include <memory>

namespace RealEngine {

    struct RenderStats {
        int drawCalls = 0;
        int triangles = 0;
        int gameObjects = 0;
        int shadowDrawCalls = 0;
    };

    class Renderer {
    public:
        Renderer();
        ~Renderer();

        void Init();
        void Draw(const Scene& scene, const Camera& camera);

        const RenderStats& GetStats() const { return stats; }
        ShadowMap& GetShadowMap() { return shadowMap; }

        // Wireframe toggle
        bool wireframe = false;
        bool shadowsEnabled = true;

    private:
        Shader objectShader;
        ShadowMap shadowMap;
        RenderStats stats;

        void SetupLighting(const Scene& scene, const Shader& shader);
    };
}
