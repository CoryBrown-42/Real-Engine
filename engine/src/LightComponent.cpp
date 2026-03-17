#include "LightComponent.h"

namespace RealEngine {
    LightComponent::LightComponent(const glm::vec3& color, float intensity)
        : color(color), intensity(intensity) {}

    LightComponent::~LightComponent() {}

    void LightComponent::Update() {}
}
