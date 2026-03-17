#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include "Component.h"

namespace RealEngine {

    struct Particle {
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 velocity = glm::vec3(0.0f);
        glm::vec4 color = glm::vec4(1.0f);
        glm::vec4 startColor = glm::vec4(1.0f);
        glm::vec4 endColor = glm::vec4(1.0f, 1.0f, 1.0f, 0.0f);
        float size = 1.0f;
        float startSize = 1.0f;
        float endSize = 0.0f;
        float life = 0.0f;
        float maxLife = 1.0f;
        float rotation = 0.0f;
        float rotationSpeed = 0.0f;
        bool active = false;
    };

    enum class EmitterShape {
        Point,
        Sphere,
        Hemisphere,
        Cone,
        Box,
        Circle
    };

    struct ParticleEmitterSettings {
        // Emission
        float emissionRate = 10.0f;         // Particles per second
        int maxParticles = 1000;
        int burstCount = 0;                  // Particles emitted in a single burst

        // Shape
        EmitterShape shape = EmitterShape::Cone;
        float shapeRadius = 1.0f;
        float coneAngle = 25.0f;             // Half-angle in degrees

        // Lifetime
        float minLifetime = 1.0f;
        float maxLifetime = 3.0f;

        // Speed
        float minSpeed = 1.0f;
        float maxSpeed = 5.0f;

        // Size
        float startSize = 0.5f;
        float endSize = 0.0f;
        bool sizeOverLifetime = true;

        // Color
        glm::vec4 startColor = glm::vec4(1.0f, 0.8f, 0.2f, 1.0f);
        glm::vec4 endColor = glm::vec4(1.0f, 0.2f, 0.0f, 0.0f);
        bool colorOverLifetime = true;

        // Physics
        glm::vec3 gravity = glm::vec3(0.0f, -9.81f, 0.0f);
        float gravityModifier = 0.1f;
        float drag = 0.0f;

        // Rotation
        float minRotation = 0.0f;
        float maxRotation = 360.0f;
        float minRotationSpeed = 0.0f;
        float maxRotationSpeed = 90.0f;

        // Rendering
        bool billboard = true;                // Always face camera
        bool worldSpace = true;               // Particles in world space vs local
        int sortingOrder = 0;
    };

    class ParticleSystem : public Component {
    public:
        ParticleSystem();
        ~ParticleSystem();

        void Update() override;
        void FixedUpdate() override;

        // Control
        void Play();
        void Stop();
        void Pause();
        void Clear();
        void Emit(int count);

        // State
        bool IsPlaying() const { return playing; }
        int GetActiveParticleCount() const;

        // Render data
        const std::vector<Particle>& GetParticles() const { return particles; }

        // Setup vertex data for rendering
        void SetupRenderData();
        void Draw();

        const char* GetTypeName() const override { return "ParticleSystem"; }

        ParticleEmitterSettings settings;

    private:
        std::vector<Particle> particles;
        float emissionAccumulator = 0.0f;
        bool playing = false;
        bool paused = false;

        // Render data
        unsigned int VAO = 0, VBO = 0;
        bool renderDataInitialized = false;

        void EmitParticle();
        void UpdateParticle(Particle& p, float dt);
        glm::vec3 GetRandomDirection() const;
        float RandomFloat(float min, float max) const;
    };
}
