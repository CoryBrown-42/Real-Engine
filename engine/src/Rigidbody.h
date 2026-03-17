#pragma once

#include "Component.h"
#include <btBulletDynamicsCommon.h>
#include <memory>

namespace RealEngine {
    class Rigidbody : public Component {
    public:
        Rigidbody(float mass, btCollisionShape* shape);
        ~Rigidbody();

        void Update() override;
        btRigidBody* GetBody() { return body.get(); }
    private:
        std::unique_ptr<btRigidBody> body;
        std::unique_ptr<btDefaultMotionState> motionState;
    };
}
