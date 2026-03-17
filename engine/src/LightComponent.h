#pragma once

#include "Component.h"
#include <glm/glm.hpp>

namespace RealEngine {
    class LightComponent : public Component {
    public:
        LightComponent(const glm::vec3& color, float intensity);
        ~LightComponent();

        void Update() override;

        const glm::vec3& GetColor() const { return color; }
        void SetColor(const glm::vec3& c) { color = c; }
        float GetIntensity() const { return intensity; }
        void SetIntensity(float i) { intensity = i; }

        const char* GetTypeName() const override { return "LightComponent"; }

    private:
        glm::vec3 color;
        float intensity;
    };
}
