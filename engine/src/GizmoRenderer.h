#pragma once

#include "Camera.h"
#include <glm/glm.hpp>

namespace RealEngine {

    enum class GizmoMode {
        Translate,
        Rotate,
        Scale
    };

    class GizmoRenderer {
    public:
        GizmoRenderer();
        ~GizmoRenderer();

        void Init();

        // Draw a wireframe box around a selected object
        void DrawSelectionBox(const Camera& camera, const glm::mat4& modelMatrix, 
                              const glm::vec3& min, const glm::vec3& max);

        // Draw transform gizmo at position
        void DrawTranslateGizmo(const Camera& camera, const glm::vec3& position);
        void DrawRotateGizmo(const Camera& camera, const glm::vec3& position);
        void DrawScaleGizmo(const Camera& camera, const glm::vec3& position);

        GizmoMode mode = GizmoMode::Translate;

    private:
        unsigned int lineShader = 0;
        unsigned int lineVAO = 0;
        unsigned int lineVBO = 0;

        void DrawLine(const Camera& camera, const glm::vec3& from, const glm::vec3& to,
                      const glm::vec3& color, float width = 2.0f);
        void DrawBox(const Camera& camera, const glm::mat4& transform,
                     const glm::vec3& min, const glm::vec3& max, const glm::vec3& color);
    };
}
