#pragma once

#include <functional>
#include <unordered_map>
#include <vector>
#include <typeindex>
#include <memory>
#include <algorithm>

namespace RealEngine {

    // Base event class
    struct Event {
        virtual ~Event() = default;
        bool handled = false;
    };

    // Specific event types
    struct WindowResizeEvent : public Event {
        int width, height;
        WindowResizeEvent(int w, int h) : width(w), height(h) {}
    };

    struct KeyEvent : public Event {
        int keyCode;
        KeyEvent(int key) : keyCode(key) {}
    };

    struct KeyPressedEvent : public KeyEvent {
        bool repeat;
        KeyPressedEvent(int key, bool repeat = false) : KeyEvent(key), repeat(repeat) {}
    };

    struct KeyReleasedEvent : public KeyEvent {
        KeyReleasedEvent(int key) : KeyEvent(key) {}
    };

    struct MouseMovedEvent : public Event {
        float x, y;
        MouseMovedEvent(float x, float y) : x(x), y(y) {}
    };

    struct MouseScrolledEvent : public Event {
        float xOffset, yOffset;
        MouseScrolledEvent(float x, float y) : xOffset(x), yOffset(y) {}
    };

    struct MouseButtonEvent : public Event {
        int button;
        MouseButtonEvent(int btn) : button(btn) {}
    };

    struct MouseButtonPressedEvent : public MouseButtonEvent {
        MouseButtonPressedEvent(int btn) : MouseButtonEvent(btn) {}
    };

    struct MouseButtonReleasedEvent : public MouseButtonEvent {
        MouseButtonReleasedEvent(int btn) : MouseButtonEvent(btn) {}
    };

    struct SceneChangedEvent : public Event {};
    struct PlayModeEvent : public Event { bool playing; PlayModeEvent(bool p) : playing(p) {} };
    struct GameObjectSelectedEvent : public Event { uint64_t objectId; GameObjectSelectedEvent(uint64_t id) : objectId(id) {} };

    // Type-safe event dispatcher
    class EventDispatcher {
    public:
        static EventDispatcher& GetInstance() {
            static EventDispatcher instance;
            return instance;
        }

        template<typename T>
        using EventHandler = std::function<void(const T&)>;

        template<typename T>
        void Subscribe(EventHandler<T> handler) {
            auto& handlers = subscribers[typeid(T)];
            handlers.push_back([handler](const Event& e) {
                handler(static_cast<const T&>(e));
            });
        }

        template<typename T>
        void Dispatch(const T& event) {
            auto it = subscribers.find(typeid(T));
            if (it != subscribers.end()) {
                for (auto& handler : it->second) {
                    handler(event);
                    if (event.handled) break;
                }
            }
        }

        void Clear() { subscribers.clear(); }

    private:
        EventDispatcher() = default;
        std::unordered_map<std::type_index, std::vector<std::function<void(const Event&)>>> subscribers;
    };
}
