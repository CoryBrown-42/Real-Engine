#pragma once

#include "Camera.h"

namespace RealEngine {

    class SkyboxRenderer {
    public:
        SkyboxRenderer();
        ~SkyboxRenderer();

        void Init();
        void Draw(const Camera& camera);

    private:
        unsigned int shaderProgram = 0;
        unsigned int VAO = 0;
        unsigned int VBO = 0;
    };
}
