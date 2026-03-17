#include "PostProcessing.h"
#include "Log.h"

#include <glm/glm.hpp>

namespace RealEngine {

    // ========== Full-screen quad vertex shader ==========
    static const char* quadVS = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoords;

out vec2 TexCoords;

void main() {
    TexCoords = aTexCoords;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    // ========== Bloom brightness extraction ==========
    static const char* bloomBrightFS = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D sceneTexture;
uniform float threshold;

void main() {
    vec3 color = texture(sceneTexture, TexCoords).rgb;
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
    if (brightness > threshold) {
        FragColor = vec4(color, 1.0);
    } else {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
    }
}
)";

    // ========== Gaussian blur (two-pass separable) ==========
    static const char* bloomBlurFS = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D image;
uniform bool horizontal;

// 5-tap Gaussian weights
const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec2 texOffset = 1.0 / vec2(textureSize(image, 0));
    vec3 result = texture(image, TexCoords).rgb * weights[0];

    if (horizontal) {
        for (int i = 1; i < 5; i++) {
            result += texture(image, TexCoords + vec2(texOffset.x * float(i), 0.0)).rgb * weights[i];
            result += texture(image, TexCoords - vec2(texOffset.x * float(i), 0.0)).rgb * weights[i];
        }
    } else {
        for (int i = 1; i < 5; i++) {
            result += texture(image, TexCoords + vec2(0.0, texOffset.y * float(i))).rgb * weights[i];
            result += texture(image, TexCoords - vec2(0.0, texOffset.y * float(i))).rgb * weights[i];
        }
    }
    FragColor = vec4(result, 1.0);
}
)";

    // ========== Composite shader (combine bloom + effects) ==========
    static const char* compositeFS = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D sceneTexture;
uniform sampler2D bloomTexture;

uniform bool bloomEnabled;
uniform float bloomIntensity;

uniform bool vignetteEnabled;
uniform float vignetteIntensity;
uniform float vignetteSmoothness;

uniform bool chromaticAberrationEnabled;
uniform float chromaticAberrationStrength;

uniform bool fxaaEnabled;
uniform float exposure;

void main() {
    vec3 color;

    // Chromatic aberration
    if (chromaticAberrationEnabled) {
        vec2 dir = TexCoords - vec2(0.5);
        float dist = length(dir);
        vec2 offset = dir * dist * chromaticAberrationStrength;

        color.r = texture(sceneTexture, TexCoords + offset).r;
        color.g = texture(sceneTexture, TexCoords).g;
        color.b = texture(sceneTexture, TexCoords - offset).b;
    } else {
        color = texture(sceneTexture, TexCoords).rgb;
    }

    // Add bloom
    if (bloomEnabled) {
        vec3 bloom = texture(bloomTexture, TexCoords).rgb;
        color += bloom * bloomIntensity;
    }

    // Exposure tone mapping
    color = vec3(1.0) - exp(-color * exposure);

    // Vignette
    if (vignetteEnabled) {
        vec2 uv = TexCoords;
        float vignette = uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
        vignette = clamp(pow(vignette * 16.0, vignetteIntensity * vignetteSmoothness), 0.0, 1.0);
        color *= vignette;
    }

    // Gamma correction
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}
)";

    PostProcessing::PostProcessing() {}

    PostProcessing::~PostProcessing() {
        if (quadVAO) glDeleteVertexArrays(1, &quadVAO);
        if (quadVBO) glDeleteBuffers(1, &quadVBO);
        if (bloomFBO[0]) glDeleteFramebuffers(2, bloomFBO);
        if (bloomTexture[0]) glDeleteTextures(2, bloomTexture);
        if (brightFBO) glDeleteFramebuffers(1, &brightFBO);
        if (brightTexture) glDeleteTextures(1, &brightTexture);
        if (outputFBO) glDeleteFramebuffers(1, &outputFBO);
        if (outputTexture) glDeleteTextures(1, &outputTexture);
    }

    void PostProcessing::Init(int w, int h) {
        width = w;
        height = h;

        bloomBrightShader = Shader(quadVS, bloomBrightFS);
        bloomBlurShader = Shader(quadVS, bloomBlurFS);
        compositeShader = Shader(quadVS, compositeFS);

        InitFullscreenQuad();
        InvalidateFBOs();

        RE_LOG_INFO("Post-processing pipeline initialized");
    }

    void PostProcessing::InitFullscreenQuad() {
        float quadVertices[] = {
            // positions   // texCoords
            -1.0f,  1.0f,  0.0f, 1.0f,
            -1.0f, -1.0f,  0.0f, 0.0f,
             1.0f, -1.0f,  1.0f, 0.0f,

            -1.0f,  1.0f,  0.0f, 1.0f,
             1.0f, -1.0f,  1.0f, 0.0f,
             1.0f,  1.0f,  1.0f, 1.0f
        };

        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void PostProcessing::InvalidateFBOs() {
        // Cleanup old
        if (bloomFBO[0]) glDeleteFramebuffers(2, bloomFBO);
        if (bloomTexture[0]) glDeleteTextures(2, bloomTexture);
        if (brightFBO) glDeleteFramebuffers(1, &brightFBO);
        if (brightTexture) glDeleteTextures(1, &brightTexture);
        if (outputFBO) glDeleteFramebuffers(1, &outputFBO);
        if (outputTexture) glDeleteTextures(1, &outputTexture);

        // Brightness extraction FBO (half resolution for performance)
        int bw = width / 2;
        int bh = height / 2;
        if (bw < 1) bw = 1;
        if (bh < 1) bh = 1;

        glGenFramebuffers(1, &brightFBO);
        glGenTextures(1, &brightTexture);
        glBindFramebuffer(GL_FRAMEBUFFER, brightFBO);
        glBindTexture(GL_TEXTURE_2D, brightTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bw, bh, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, brightTexture, 0);

        // Bloom ping-pong FBOs (half resolution)
        glGenFramebuffers(2, bloomFBO);
        glGenTextures(2, bloomTexture);
        for (int i = 0; i < 2; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);
            glBindTexture(GL_TEXTURE_2D, bloomTexture[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bw, bh, 0, GL_RGBA, GL_FLOAT, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTexture[i], 0);
        }

        // Output FBO (full resolution)
        glGenFramebuffers(1, &outputFBO);
        glGenTextures(1, &outputTexture);
        glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
        glBindTexture(GL_TEXTURE_2D, outputTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, outputTexture, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void PostProcessing::Resize(int w, int h) {
        if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return;
        if (w == width && h == height) return;
        width = w;
        height = h;
        InvalidateFBOs();
    }

    void PostProcessing::BloomPass(unsigned int sceneTexture) {
        int bw = width / 2;
        int bh = height / 2;
        if (bw < 1) bw = 1;
        if (bh < 1) bh = 1;

        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(quadVAO);

        // 1. Extract bright pixels
        glBindFramebuffer(GL_FRAMEBUFFER, brightFBO);
        glViewport(0, 0, bw, bh);
        glClear(GL_COLOR_BUFFER_BIT);

        bloomBrightShader.Bind();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sceneTexture);
        bloomBrightShader.SetInt("sceneTexture", 0);
        bloomBrightShader.SetFloat("threshold", settings.bloomThreshold);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        bloomBrightShader.Unbind();

        // 2. Gaussian blur ping-pong
        bool horizontal = true;
        bool firstIteration = true;
        bloomBlurShader.Bind();

        for (int i = 0; i < settings.bloomIterations * 2; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[horizontal ? 1 : 0]);
            glViewport(0, 0, bw, bh);

            bloomBlurShader.SetBool("horizontal", horizontal);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, firstIteration ? brightTexture : bloomTexture[horizontal ? 0 : 1]);
            bloomBlurShader.SetInt("image", 0);

            glDrawArrays(GL_TRIANGLES, 0, 6);

            horizontal = !horizontal;
            firstIteration = false;
        }

        bloomBlurShader.Unbind();
        glBindVertexArray(0);
    }

    void PostProcessing::Process(unsigned int sceneTexture, unsigned int destinationFBO,
                                  int destWidth, int destHeight) {
        if (destWidth <= 0) destWidth = width;
        if (destHeight <= 0) destHeight = height;

        // Bloom pass
        if (settings.bloomEnabled) {
            BloomPass(sceneTexture);
        }

        // Composite pass - render to output FBO
        glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);

        compositeShader.Bind();

        // Scene texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sceneTexture);
        compositeShader.SetInt("sceneTexture", 0);

        // Bloom texture (last ping-pong result)
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, settings.bloomEnabled ? bloomTexture[0] : 0);
        compositeShader.SetInt("bloomTexture", 1);

        // Settings
        compositeShader.SetBool("bloomEnabled", settings.bloomEnabled);
        compositeShader.SetFloat("bloomIntensity", settings.bloomIntensity);
        compositeShader.SetBool("vignetteEnabled", settings.vignetteEnabled);
        compositeShader.SetFloat("vignetteIntensity", settings.vignetteIntensity);
        compositeShader.SetFloat("vignetteSmoothness", settings.vignetteSmoothness);
        compositeShader.SetBool("chromaticAberrationEnabled", settings.chromaticAberrationEnabled);
        compositeShader.SetFloat("chromaticAberrationStrength", settings.chromaticAberrationStrength);
        compositeShader.SetBool("fxaaEnabled", settings.fxaaEnabled);
        compositeShader.SetFloat("exposure", settings.exposure);

        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        compositeShader.Unbind();

        glEnable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}
