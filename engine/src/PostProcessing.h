#pragma once

#include <glad/gl.h>
#include "Shader.h"

namespace RealEngine {

    struct PostProcessSettings {
        // Bloom
        bool bloomEnabled = true;
        float bloomThreshold = 1.0f;
        float bloomIntensity = 0.3f;
        int bloomIterations = 5;

        // Vignette
        bool vignetteEnabled = true;
        float vignetteIntensity = 0.3f;
        float vignetteSmoothness = 2.0f;

        // Chromatic Aberration
        bool chromaticAberrationEnabled = false;
        float chromaticAberrationStrength = 0.005f;

        // FXAA
        bool fxaaEnabled = true;

        // Exposure / tonemapping (for HDR)
        float exposure = 1.0f;
    };

    class PostProcessing {
    public:
        PostProcessing();
        ~PostProcessing();

        void Init(int width, int height);
        void Resize(int width, int height);

        // Process the scene texture and write result to destination FBO (0 = default)
        void Process(unsigned int sceneTexture, unsigned int destinationFBO = 0,
                     int destWidth = 0, int destHeight = 0);

        PostProcessSettings& GetSettings() { return settings; }
        const PostProcessSettings& GetSettings() const { return settings; }

        // Get the final processed texture (for use in ImGui)
        unsigned int GetOutputTexture() const { return outputTexture; }

    private:
        void InitFullscreenQuad();
        void InitBloomFBOs();
        void BloomPass(unsigned int sceneTexture);

        // Full-screen quad
        unsigned int quadVAO = 0;
        unsigned int quadVBO = 0;

        // Bloom ping-pong FBOs
        unsigned int bloomFBO[2] = {};
        unsigned int bloomTexture[2] = {};
        unsigned int brightFBO = 0;
        unsigned int brightTexture = 0;

        // Output
        unsigned int outputFBO = 0;
        unsigned int outputTexture = 0;

        // Shaders
        Shader bloomBrightShader;
        Shader bloomBlurShader;
        Shader compositeShader;

        PostProcessSettings settings;

        int width = 1280;
        int height = 720;

        void InvalidateFBOs();
    };
}
