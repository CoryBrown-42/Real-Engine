#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>

namespace RealEngine {

    // Audio clip handle
    struct AudioClip {
        std::string name;
        std::string filePath;
        float duration = 0.0f;
        bool isLoaded = false;
        // In a full implementation, this would hold PCM data or a handle to an audio API resource
    };

    // Audio source settings (per-instance playback)
    struct AudioSourceSettings {
        float volume = 1.0f;
        float pitch = 1.0f;
        bool loop = false;
        bool spatial = false;       // 3D spatialized audio
        float minDistance = 1.0f;
        float maxDistance = 500.0f;
        float rolloffFactor = 1.0f;
    };

    // Placeholder audio system - stub for future OpenAL/FMOD integration
    class AudioSystem {
    public:
        static AudioSystem& GetInstance() {
            static AudioSystem instance;
            return instance;
        }

        void Init();
        void Update();
        void Shutdown();

        // Clip management
        std::shared_ptr<AudioClip> LoadClip(const std::string& path);
        void UnloadClip(const std::string& name);

        // Playback
        void Play(const std::string& clipName, const AudioSourceSettings& settings = {});
        void PlayOneShot(const std::string& clipName, float volume = 1.0f);
        void Stop(const std::string& clipName);
        void StopAll();
        void Pause(const std::string& clipName);
        void Resume(const std::string& clipName);

        // Global controls
        void SetMasterVolume(float volume) { masterVolume = volume; }
        float GetMasterVolume() const { return masterVolume; }
        void SetMuted(bool muted) { isMuted = muted; }
        bool IsMuted() const { return isMuted; }

        // Listener (for 3D audio)
        void SetListenerPosition(float x, float y, float z);
        void SetListenerOrientation(float fx, float fy, float fz, float ux, float uy, float uz);

    private:
        AudioSystem() = default;
        ~AudioSystem() = default;

        std::unordered_map<std::string, std::shared_ptr<AudioClip>> clips;
        float masterVolume = 1.0f;
        bool isMuted = false;
        bool initialized = false;
    };
}
