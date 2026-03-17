#pragma once

#include "Component.h"
#include "Model.h"
#include <memory>

namespace RealEngine {
    class ModelComponent : public Component {
    public:
        ModelComponent(const char* path);
        ~ModelComponent();

        void Update() override;
        void Draw();

        const char* GetTypeName() const override { return "ModelComponent"; }

    private:
        std::shared_ptr<Model> model;
    };
}
