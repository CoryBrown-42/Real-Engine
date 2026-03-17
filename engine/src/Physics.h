#pragma once

#include <btBulletDynamicsCommon.h>
#include <memory>

namespace RealEngine {
    class Physics {
    public:
        static Physics& GetInstance() {
            static Physics instance;
            return instance;
        }

        void Init();
        void Update(float deltaTime);
        void Shutdown();

        btDiscreteDynamicsWorld* GetWorld() { return dynamicsWorld.get(); }

    private:
        Physics();
        ~Physics();

        std::unique_ptr<btBroadphaseInterface> broadphase;
        std::unique_ptr<btDefaultCollisionConfiguration> collisionConfiguration;
        std::unique_ptr<btCollisionDispatcher> dispatcher;
        std::unique_ptr<btSequentialImpulseConstraintSolver> solver;
        std::unique_ptr<btDiscreteDynamicsWorld> dynamicsWorld;
    };
}
