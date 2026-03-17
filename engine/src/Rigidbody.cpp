#include "Rigidbody.h"
#include "GameObject.h"
#include "Physics.h"
#include <glm/gtc/type_ptr.hpp>

namespace RealEngine {
    Rigidbody::Rigidbody(float mass, btCollisionShape* shape) {
        btTransform transform;
        transform.setIdentity();

        btVector3 localInertia(0, 0, 0);
        if (mass != 0.0f)
            shape->calculateLocalInertia(mass, localInertia);
        
        motionState = std::make_unique<btDefaultMotionState>(transform);
        btRigidBody::btRigidBodyConstructionInfo rbInfo(mass, motionState.get(), shape, localInertia);
        body = std::make_unique<btRigidBody>(rbInfo);

        Physics::GetInstance().GetWorld()->addRigidBody(body.get());
    }

    Rigidbody::~Rigidbody() {
        Physics::GetInstance().GetWorld()->removeRigidBody(body.get());
    }

    void Rigidbody::Update() {
        btTransform trans;
        body->getMotionState()->getWorldTransform(trans);

        // Extract position and rotation from Bullet and apply to Transform
        btVector3 btPos = trans.getOrigin();
        btQuaternion btRot = trans.getRotation();
        gameObject->transform.position = glm::vec3(btPos.x(), btPos.y(), btPos.z());
        gameObject->transform.rotation = glm::quat(btRot.w(), btRot.x(), btRot.y(), btRot.z());
        gameObject->transform.SetDirty();
    }
}
