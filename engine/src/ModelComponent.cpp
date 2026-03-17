#include "ModelComponent.h"

namespace RealEngine {
    ModelComponent::ModelComponent(const char* path) {
        model = std::make_shared<Model>(path);
    }

    ModelComponent::~ModelComponent() {}

    void ModelComponent::Update() {}

    void ModelComponent::Draw() {
        model->Draw();
    }
}
