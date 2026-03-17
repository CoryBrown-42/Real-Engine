#pragma once

namespace RealEngine {

    class Time {
    public:
        static Time& GetInstance() {
            static Time instance;
            return instance;
        }

        void Update(float currentTime);

        float GetDeltaTime() const { return deltaTime * timeScale; }
        float GetUnscaledDeltaTime() const { return deltaTime; }
        float GetTime() const { return time; }
        float GetTimeScale() const { return timeScale; }
        void SetTimeScale(float scale) { timeScale = scale; }
        int GetFPS() const { return fps; }
        float GetFixedDeltaTime() const { return fixedDeltaTime; }
        void SetFixedDeltaTime(float dt) { fixedDeltaTime = dt; }

        // For fixed update accumulation
        float GetFixedTimeAccumulator() const { return fixedTimeAccumulator; }
        void ConsumeFixedTime() { fixedTimeAccumulator -= fixedDeltaTime; }
        bool ShouldRunFixedUpdate() const { return fixedTimeAccumulator >= fixedDeltaTime; }

    private:
        Time() = default;

        float time = 0.0f;
        float deltaTime = 0.0f;
        float lastFrameTime = 0.0f;
        float timeScale = 1.0f;
        float fixedDeltaTime = 1.0f / 60.0f;
        float fixedTimeAccumulator = 0.0f;

        // FPS counter
        int fps = 0;
        int frameCount = 0;
        float fpsTimer = 0.0f;
    };
}
