#include "TimeManager.h"

namespace RealEngine {

    void Time::Update(float currentTime) {
        deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        time = currentTime;

        // Clamp delta to avoid spiral of death
        if (deltaTime > 0.25f) deltaTime = 0.25f;

        fixedTimeAccumulator += deltaTime;

        // FPS counter
        frameCount++;
        fpsTimer += deltaTime;
        if (fpsTimer >= 1.0f) {
            fps = frameCount;
            frameCount = 0;
            fpsTimer -= 1.0f;
        }
    }
}
