#include "SkyboxRenderer.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace RealEngine {

    // Procedural gradient sky shader (no cubemap needed)
    static const char* skyVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;

out vec3 WorldDir;

void main() {
    WorldDir = aPos;
    // Remove translation from view matrix
    mat4 rotView = mat4(mat3(view));
    vec4 clipPos = projection * rotView * vec4(aPos, 1.0);
    gl_Position = clipPos.xyww; // Ensure depth = 1.0 (farthest)
}
)";

    static const char* skyFS = R"(
#version 330 core
in vec3 WorldDir;
out vec4 FragColor;

uniform vec3 topColor;
uniform vec3 horizonColor;
uniform vec3 bottomColor;
uniform float sunSize;
uniform vec3 sunDir;
uniform vec3 sunColor;

void main() {
    vec3 dir = normalize(WorldDir);

    // Sky gradient
    float t = dir.y * 0.5 + 0.5; // map -1..1 to 0..1
    vec3 sky;
    if (dir.y >= 0.0) {
        sky = mix(horizonColor, topColor, pow(t, 0.7));
    } else {
        sky = mix(horizonColor, bottomColor, pow(1.0 - t, 0.5));
    }

    // Simple sun disc
    float sunDot = dot(dir, normalize(sunDir));
    if (sunDot > (1.0 - sunSize)) {
        float sunIntensity = smoothstep(1.0 - sunSize, 1.0 - sunSize * 0.3, sunDot);
        sky += sunColor * sunIntensity * 2.0;
    }

    // Sun glow/halo
    float halo = pow(max(sunDot, 0.0), 32.0);
    sky += sunColor * halo * 0.3;

    // Gamma correction
    sky = pow(sky, vec3(1.0 / 2.2));

    FragColor = vec4(sky, 1.0);
}
)";

    // Skybox cube vertices
    static float skyboxVertices[] = {
        -1.0f,  1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,   1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,   1.0f,  1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,   1.0f, -1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   1.0f,  1.0f, -1.0f,   1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   1.0f, -1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,   1.0f,  1.0f, -1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f
    };

    SkyboxRenderer::SkyboxRenderer() {}

    SkyboxRenderer::~SkyboxRenderer() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (shaderProgram) glDeleteProgram(shaderProgram);
    }

    void SkyboxRenderer::Init() {
        // Compile shader
        unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vs, 1, &skyVS, NULL);
        glCompileShader(vs);

        unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fs, 1, &skyFS, NULL);
        glCompileShader(fs);

        shaderProgram = glCreateProgram();
        glAttachShader(shaderProgram, vs);
        glAttachShader(shaderProgram, fs);
        glLinkProgram(shaderProgram);

        glDeleteShader(vs);
        glDeleteShader(fs);

        // Setup VAO
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void SkyboxRenderer::Draw(const Camera& camera) {
        glDepthFunc(GL_LEQUAL); // Draw at farthest depth
        glUseProgram(shaderProgram);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE,
                           glm::value_ptr(camera.GetViewMatrix()));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE,
                           glm::value_ptr(camera.GetProjectionMatrix()));

        // Sky colors
        glUniform3f(glGetUniformLocation(shaderProgram, "topColor"), 0.15f, 0.35f, 0.75f);
        glUniform3f(glGetUniformLocation(shaderProgram, "horizonColor"), 0.55f, 0.65f, 0.8f);
        glUniform3f(glGetUniformLocation(shaderProgram, "bottomColor"), 0.2f, 0.2f, 0.22f);

        // Sun
        glUniform3f(glGetUniformLocation(shaderProgram, "sunDir"), 0.4f, 0.6f, 0.3f);
        glUniform3f(glGetUniformLocation(shaderProgram, "sunColor"), 1.0f, 0.95f, 0.8f);
        glUniform1f(glGetUniformLocation(shaderProgram, "sunSize"), 0.02f);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        glDepthFunc(GL_LESS); // Restore default
    }
}
