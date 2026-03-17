#pragma once

#include "Component.h"
#include "Camera.h"
#include <memory>

namespace RealEngine {
    class CameraComponent : public Component {
    public:
        CameraComponent();
        ~CameraComponent();

        void Update() override;

        Camera& GetCamera() { return camera; }
        const char* GetTypeName() const override { return "CameraComponent"; }

    private:
        Camera camera;
    };
}
