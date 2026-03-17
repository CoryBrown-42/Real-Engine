#include "GridRenderer.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

namespace RealEngine {

    static const char* gridVertexShader = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

uniform mat4 view;
uniform mat4 projection;

out vec3 FragColor;
out float DistFromCenter;

void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
    FragColor = aColor;
    DistFromCenter = length(aPos.xz);
}
)";

    static const char* gridFragmentShader = R"(
#version 330 core
in vec3 FragColor;
in float DistFromCenter;
out vec4 outColor;

void main() {
    // Fade grid lines based on distance from center
    float alpha = 1.0 - smoothstep(30.0, 80.0, DistFromCenter);
    outColor = vec4(FragColor, alpha);
}
)";

    GridRenderer::GridRenderer() {}
    GridRenderer::~GridRenderer() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (shaderProgram) glDeleteProgram(shaderProgram);
    }

    void GridRenderer::Init() {
        // Compile shaders
        unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vs, 1, &gridVertexShader, NULL);
        glCompileShader(vs);

        unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fs, 1, &gridFragmentShader, NULL);
        glCompileShader(fs);

        shaderProgram = glCreateProgram();
        glAttachShader(shaderProgram, vs);
        glAttachShader(shaderProgram, fs);
        glLinkProgram(shaderProgram);

        glDeleteShader(vs);
        glDeleteShader(fs);

        // Generate grid vertices
        std::vector<float> vertices;
        const int gridSize = 80;
        const float gridSpacing = 1.0f;

        auto addLine = [&](float x1, float y1, float z1, float x2, float y2, float z2,
                           float r, float g, float b) {
            vertices.insert(vertices.end(), {x1, y1, z1, r, g, b});
            vertices.insert(vertices.end(), {x2, y2, z2, r, g, b});
        };

        for (int i = -gridSize; i <= gridSize; i++) {
            float pos = i * gridSpacing;

            // Color: X and Z axes are colored, others are gray
            float r, g, b;
            if (i == 0) {
                // Z-axis line (blue)
                addLine(pos, 0.0f, -gridSize * gridSpacing, pos, 0.0f, gridSize * gridSpacing,
                        0.2f, 0.2f, 0.8f);
                // X-axis line (red)
                addLine(-gridSize * gridSpacing, 0.0f, pos, gridSize * gridSpacing, 0.0f, pos,
                        0.8f, 0.2f, 0.2f);
            } else {
                // Regular grid lines
                float intensity = (i % 10 == 0) ? 0.35f : 0.18f;
                r = g = b = intensity;

                addLine(pos, 0.0f, -gridSize * gridSpacing, pos, 0.0f, gridSize * gridSpacing, r, g, b);
                addLine(-gridSize * gridSpacing, 0.0f, pos, gridSize * gridSpacing, 0.0f, pos, r, g, b);
            }
        }

        vertexCount = (int)(vertices.size() / 6);

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        // Position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Color
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }

    void GridRenderer::Draw(const Camera& camera) {
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE,
                           glm::value_ptr(camera.GetViewMatrix()));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE,
                           glm::value_ptr(camera.GetProjectionMatrix()));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glLineWidth(1.0f);

        glBindVertexArray(VAO);
        glDrawArrays(GL_LINES, 0, vertexCount);
        glBindVertexArray(0);
    }
}
