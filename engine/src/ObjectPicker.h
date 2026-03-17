#pragma once

#include "Camera.h"
#include "Scene.h"
#include "Shader.h"
#include <glm/glm.hpp>
#include <memory>

namespace RealEngine {

    class ObjectPicker {
    public:
        ObjectPicker();
        ~ObjectPicker();

        void Init(int width = 1280, int height = 720);
        void Resize(int width, int height);

        // Render the scene with object IDs as colors
        void RenderObjectIDs(const Scene& scene, const Camera& camera);

        // Read back the object ID at a given pixel coordinate
        // Returns -1 if no object (background)
        int Pick(int mouseX, int mouseY);

    private:
        unsigned int fbo = 0;
        unsigned int colorAttachment = 0;  // R32I integer texture
        unsigned int depthAttachment = 0;
        int width = 1280;
        int height = 720;

        Shader pickShader;

        void Invalidate();
    };
}
