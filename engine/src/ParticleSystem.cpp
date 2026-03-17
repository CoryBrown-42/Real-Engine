#include "ParticleSystem.h"
#include "GameObject.h"
#include "TimeManager.h"

#include <glad/gl.h>
#include <random>
#include <algorithm>
#include <cmath>

namespace RealEngine {

    static std::mt19937& GetRNG() {
        static std::random_device rd;
        static std::mt19937 rng(rd());
        return rng;
    }

    ParticleSystem::ParticleSystem() {}

    ParticleSystem::~ParticleSystem() {
        if (renderDataInitialized) {
            glDeleteVertexArrays(1, &VAO);
            glDeleteBuffers(1, &VBO);
        }
    }

    void ParticleSystem::Play() {
        playing = true;
        paused = false;
    }

    void ParticleSystem::Stop() {
        playing = false;
        paused = false;
    }

    void ParticleSystem::Pause() {
        paused = true;
    }

    void ParticleSystem::Clear() {
        for (auto& p : particles) {
            p.active = false;
        }
    }

    void ParticleSystem::Emit(int count) {
        for (int i = 0; i < count; i++) {
            EmitParticle();
        }
    }

    int ParticleSystem::GetActiveParticleCount() const {
        return (int)std::count_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.active; });
    }

    void ParticleSystem::Update() {
        if (!playing || paused) return;

        float dt = Time::GetInstance().GetDeltaTime();

        // Emission
        emissionAccumulator += settings.emissionRate * dt;
        while (emissionAccumulator >= 1.0f) {
            EmitParticle();
            emissionAccumulator -= 1.0f;
        }

        // Update existing particles
        for (auto& p : particles) {
            if (!p.active) continue;
            UpdateParticle(p, dt);
        }
    }

    void ParticleSystem::FixedUpdate() {
        // Could use this for physics-synced particle updates
    }

    void ParticleSystem::EmitParticle() {
        // Find inactive particle or expand
        Particle* target = nullptr;
        for (auto& p : particles) {
            if (!p.active) { target = &p; break; }
        }

        if (!target) {
            if ((int)particles.size() >= settings.maxParticles) return;
            particles.emplace_back();
            target = &particles.back();
        }

        Particle& p = *target;
        p.active = true;
        p.life = 0.0f;
        p.maxLife = RandomFloat(settings.minLifetime, settings.maxLifetime);
        p.startSize = settings.startSize;
        p.endSize = settings.endSize;
        p.size = settings.startSize;
        p.startColor = settings.startColor;
        p.endColor = settings.endColor;
        p.color = settings.startColor;
        p.rotation = RandomFloat(settings.minRotation, settings.maxRotation);
        p.rotationSpeed = RandomFloat(settings.minRotationSpeed, settings.maxRotationSpeed);

        // Position from emitter
        glm::vec3 emitterPos = glm::vec3(0.0f);
        if (gameObject && settings.worldSpace) {
            emitterPos = gameObject->transform.GetWorldPosition();
        }

        switch (settings.shape) {
            case EmitterShape::Point:
                p.position = emitterPos;
                break;
            case EmitterShape::Sphere: {
                glm::vec3 dir = GetRandomDirection();
                p.position = emitterPos + dir * RandomFloat(0.0f, settings.shapeRadius);
                break;
            }
            case EmitterShape::Hemisphere: {
                glm::vec3 dir = GetRandomDirection();
                if (dir.y < 0) dir.y = -dir.y;
                p.position = emitterPos + dir * RandomFloat(0.0f, settings.shapeRadius);
                break;
            }
            case EmitterShape::Box: {
                float r = settings.shapeRadius;
                p.position = emitterPos + glm::vec3(
                    RandomFloat(-r, r), RandomFloat(-r, r), RandomFloat(-r, r));
                break;
            }
            case EmitterShape::Circle: {
                float angle = RandomFloat(0.0f, 6.2831853f);
                float radius = RandomFloat(0.0f, settings.shapeRadius);
                p.position = emitterPos + glm::vec3(cos(angle) * radius, 0.0f, sin(angle) * radius);
                break;
            }
            default:
            case EmitterShape::Cone: {
                float coneRad = glm::radians(settings.coneAngle);
                float theta = RandomFloat(0.0f, 6.2831853f);
                float phi = RandomFloat(0.0f, coneRad);
                glm::vec3 dir(sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta));
                p.position = emitterPos;
                p.velocity = dir * RandomFloat(settings.minSpeed, settings.maxSpeed);
                return; // velocity already set
            }
        }

        // Default velocity for non-cone shapes
        glm::vec3 dir = GetRandomDirection();
        p.velocity = dir * RandomFloat(settings.minSpeed, settings.maxSpeed);
    }

    void ParticleSystem::UpdateParticle(Particle& p, float dt) {
        p.life += dt;
        if (p.life >= p.maxLife) {
            p.active = false;
            return;
        }

        float t = p.life / p.maxLife; // 0..1 over lifetime

        // Apply gravity and drag
        p.velocity += settings.gravity * settings.gravityModifier * dt;
        p.velocity *= (1.0f - settings.drag * dt);

        // Move
        p.position += p.velocity * dt;

        // Size over lifetime
        if (settings.sizeOverLifetime) {
            p.size = glm::mix(p.startSize, p.endSize, t);
        }

        // Color over lifetime
        if (settings.colorOverLifetime) {
            p.color = glm::mix(p.startColor, p.endColor, t);
        }

        // Rotation
        p.rotation += p.rotationSpeed * dt;
    }

    void ParticleSystem::SetupRenderData() {
        if (renderDataInitialized) return;

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        // Position (3) + Color (4) + Size (1) + Rotation (1) = 9 floats per particle
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(7 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(8 * sizeof(float)));

        glBindVertexArray(0);
        renderDataInitialized = true;
    }

    void ParticleSystem::Draw() {
        if (!renderDataInitialized) SetupRenderData();

        std::vector<float> data;
        int activeCount = 0;
        for (const auto& p : particles) {
            if (!p.active) continue;
            data.push_back(p.position.x);
            data.push_back(p.position.y);
            data.push_back(p.position.z);
            data.push_back(p.color.r);
            data.push_back(p.color.g);
            data.push_back(p.color.b);
            data.push_back(p.color.a);
            data.push_back(p.size);
            data.push_back(p.rotation);
            activeCount++;
        }

        if (activeCount == 0) return;

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_DYNAMIC_DRAW);
        glDrawArrays(GL_POINTS, 0, activeCount);
        glBindVertexArray(0);
    }

    glm::vec3 ParticleSystem::GetRandomDirection() const {
        float theta = RandomFloat(0.0f, 6.2831853f);
        float phi = RandomFloat(-1.0f, 1.0f);
        float r = sqrt(1.0f - phi * phi);
        return glm::vec3(r * cos(theta), phi, r * sin(theta));
    }

    float ParticleSystem::RandomFloat(float min, float max) const {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(GetRNG());
    }
}
