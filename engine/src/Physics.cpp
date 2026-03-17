#include "Physics.h"

namespace RealEngine {
    Physics::Physics() {}
    Physics::~Physics() {}

    void Physics::Init() {
        collisionConfiguration = std::make_unique<btDefaultCollisionConfiguration>();
        dispatcher = std::make_unique<btCollisionDispatcher>(collisionConfiguration.get());
        broadphase = std::make_unique<btDbvtBroadphase>();
        solver = std::make_unique<btSequentialImpulseConstraintSolver>();
        dynamicsWorld = std::make_unique<btDiscreteDynamicsWorld>(dispatcher.get(), broadphase.get(), solver.get(), collisionConfiguration.get());
        dynamicsWorld->setGravity(btVector3(0, -9.81f, 0));
    }

    void Physics::Update(float deltaTime) {
        dynamicsWorld->stepSimulation(deltaTime);
    }

    void Physics::Shutdown() {
    }
}
