#include "GizmoRenderer.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <vector>

namespace RealEngine {

    static const char* lineVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 mvp;
void main() {
    gl_Position = mvp * vec4(aPos, 1.0);
}
)";

    static const char* lineFS = R"(
#version 330 core
uniform vec3 lineColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(lineColor, 1.0);
}
)";

    GizmoRenderer::GizmoRenderer() {}

    GizmoRenderer::~GizmoRenderer() {
        if (lineVAO) glDeleteVertexArrays(1, &lineVAO);
        if (lineVBO) glDeleteBuffers(1, &lineVBO);
        if (lineShader) glDeleteProgram(lineShader);
    }

    void GizmoRenderer::Init() {
        unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vs, 1, &lineVS, NULL);
        glCompileShader(vs);

        unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fs, 1, &lineFS, NULL);
        glCompileShader(fs);

        lineShader = glCreateProgram();
        glAttachShader(lineShader, vs);
        glAttachShader(lineShader, fs);
        glLinkProgram(lineShader);

        glDeleteShader(vs);
        glDeleteShader(fs);

        // Dynamic VBO for line drawing
        glGenVertexArrays(1, &lineVAO);
        glGenBuffers(1, &lineVBO);

        glBindVertexArray(lineVAO);
        glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 100, nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void GizmoRenderer::DrawLine(const Camera& camera, const glm::vec3& from, const glm::vec3& to,
                                  const glm::vec3& color, float width) {
        float verts[] = { from.x, from.y, from.z, to.x, to.y, to.z };

        glm::mat4 mvp = camera.GetProjectionMatrix() * camera.GetViewMatrix();

        glUseProgram(lineShader);
        glUniformMatrix4fv(glGetUniformLocation(lineShader, "mvp"), 1, GL_FALSE, glm::value_ptr(mvp));
        glUniform3fv(glGetUniformLocation(lineShader, "lineColor"), 1, glm::value_ptr(color));

        glBindVertexArray(lineVAO);
        glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);

        glLineWidth(width);
        glDrawArrays(GL_LINES, 0, 2);
        glBindVertexArray(0);
    }

    void GizmoRenderer::DrawBox(const Camera& camera, const glm::mat4& transform,
                                 const glm::vec3& min, const glm::vec3& max, const glm::vec3& color) {
        // 12 line edges of a box
        glm::vec3 corners[8] = {
            {min.x, min.y, min.z}, {max.x, min.y, min.z},
            {max.x, max.y, min.z}, {min.x, max.y, min.z},
            {min.x, min.y, max.z}, {max.x, min.y, max.z},
            {max.x, max.y, max.z}, {min.x, max.y, max.z}
        };

        // Transform corners
        for (int i = 0; i < 8; i++) {
            glm::vec4 p = transform * glm::vec4(corners[i], 1.0f);
            corners[i] = glm::vec3(p);
        }

        int edges[][2] = {
            {0,1},{1,2},{2,3},{3,0},  // front
            {4,5},{5,6},{6,7},{7,4},  // back
            {0,4},{1,5},{2,6},{3,7}   // connections
        };

        for (auto& e : edges) {
            DrawLine(camera, corners[e[0]], corners[e[1]], color, 2.0f);
        }
    }

    void GizmoRenderer::DrawSelectionBox(const Camera& camera, const glm::mat4& modelMatrix,
                                          const glm::vec3& min, const glm::vec3& max) {
        // Slightly expand the box
        glm::vec3 padding(0.02f);
        glDisable(GL_DEPTH_TEST);
        DrawBox(camera, modelMatrix, min - padding, max + padding, glm::vec3(1.0f, 0.6f, 0.0f));
        glEnable(GL_DEPTH_TEST);
    }

    void GizmoRenderer::DrawTranslateGizmo(const Camera& camera, const glm::vec3& position) {
        float length = 1.5f;
        float arrowSize = 0.15f;

        glDisable(GL_DEPTH_TEST);

        // X axis (red)
        DrawLine(camera, position, position + glm::vec3(length, 0, 0), glm::vec3(1, 0.2f, 0.2f), 3.0f);
        // Y axis (green)
        DrawLine(camera, position, position + glm::vec3(0, length, 0), glm::vec3(0.2f, 1, 0.2f), 3.0f);
        // Z axis (blue)
        DrawLine(camera, position, position + glm::vec3(0, 0, length), glm::vec3(0.3f, 0.3f, 1), 3.0f);

        // Arrow heads (simple lines)
        glm::vec3 ax = position + glm::vec3(length, 0, 0);
        DrawLine(camera, ax, ax + glm::vec3(-arrowSize, arrowSize, 0), glm::vec3(1, 0.2f, 0.2f), 2.0f);
        DrawLine(camera, ax, ax + glm::vec3(-arrowSize, -arrowSize, 0), glm::vec3(1, 0.2f, 0.2f), 2.0f);

        glm::vec3 ay = position + glm::vec3(0, length, 0);
        DrawLine(camera, ay, ay + glm::vec3(arrowSize, -arrowSize, 0), glm::vec3(0.2f, 1, 0.2f), 2.0f);
        DrawLine(camera, ay, ay + glm::vec3(-arrowSize, -arrowSize, 0), glm::vec3(0.2f, 1, 0.2f), 2.0f);

        glm::vec3 az = position + glm::vec3(0, 0, length);
        DrawLine(camera, az, az + glm::vec3(0, arrowSize, -arrowSize), glm::vec3(0.3f, 0.3f, 1), 2.0f);
        DrawLine(camera, az, az + glm::vec3(0, -arrowSize, -arrowSize), glm::vec3(0.3f, 0.3f, 1), 2.0f);

        glEnable(GL_DEPTH_TEST);
    }

    void GizmoRenderer::DrawRotateGizmo(const Camera& camera, const glm::vec3& position) {
        float radius = 1.2f;
        int segments = 48;

        glDisable(GL_DEPTH_TEST);

        // X ring (red) - in YZ plane
        for (int i = 0; i < segments; i++) {
            float a0 = (float)i / segments * 6.2831853f;
            float a1 = (float)(i + 1) / segments * 6.2831853f;
            glm::vec3 p0 = position + glm::vec3(0, cosf(a0), sinf(a0)) * radius;
            glm::vec3 p1 = position + glm::vec3(0, cosf(a1), sinf(a1)) * radius;
            DrawLine(camera, p0, p1, glm::vec3(1, 0.2f, 0.2f), 2.0f);
        }

        // Y ring (green) - in XZ plane
        for (int i = 0; i < segments; i++) {
            float a0 = (float)i / segments * 6.2831853f;
            float a1 = (float)(i + 1) / segments * 6.2831853f;
            glm::vec3 p0 = position + glm::vec3(cosf(a0), 0, sinf(a0)) * radius;
            glm::vec3 p1 = position + glm::vec3(cosf(a1), 0, sinf(a1)) * radius;
            DrawLine(camera, p0, p1, glm::vec3(0.2f, 1, 0.2f), 2.0f);
        }

        // Z ring (blue) - in XY plane
        for (int i = 0; i < segments; i++) {
            float a0 = (float)i / segments * 6.2831853f;
            float a1 = (float)(i + 1) / segments * 6.2831853f;
            glm::vec3 p0 = position + glm::vec3(cosf(a0), sinf(a0), 0) * radius;
            glm::vec3 p1 = position + glm::vec3(cosf(a1), sinf(a1), 0) * radius;
            DrawLine(camera, p0, p1, glm::vec3(0.3f, 0.3f, 1), 2.0f);
        }

        glEnable(GL_DEPTH_TEST);
    }

    void GizmoRenderer::DrawScaleGizmo(const Camera& camera, const glm::vec3& position) {
        float length = 1.5f;
        float cubeSize = 0.1f;

        glDisable(GL_DEPTH_TEST);

        // X axis (red)
        DrawLine(camera, position, position + glm::vec3(length, 0, 0), glm::vec3(1, 0.2f, 0.2f), 3.0f);
        // Y axis (green)
        DrawLine(camera, position, position + glm::vec3(0, length, 0), glm::vec3(0.2f, 1, 0.2f), 3.0f);
        // Z axis (blue)
        DrawLine(camera, position, position + glm::vec3(0, 0, length), glm::vec3(0.3f, 0.3f, 1), 3.0f);

        // Cube endpoints (as small boxes)
        glm::vec3 ends[3] = {
            position + glm::vec3(length, 0, 0),
            position + glm::vec3(0, length, 0),
            position + glm::vec3(0, 0, length)
        };
        glm::vec3 colors[3] = {
            {1, 0.2f, 0.2f}, {0.2f, 1, 0.2f}, {0.3f, 0.3f, 1}
        };
        for (int i = 0; i < 3; i++) {
            DrawBox(camera, glm::mat4(1.0f),
                    ends[i] - glm::vec3(cubeSize), ends[i] + glm::vec3(cubeSize), colors[i]);
        }

        glEnable(GL_DEPTH_TEST);
    }
}
