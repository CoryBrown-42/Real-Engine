#pragma once

#include <string>

namespace RealEngine {
    class GameObject;

    class Component {
    public:
        virtual ~Component() = default;

        // Lifecycle
        virtual void Awake() {}       // Called once when component is created
        virtual void Start() {}       // Called before the first Update
        virtual void Update() {}      // Called every frame
        virtual void FixedUpdate() {} // Called at fixed time intervals (physics)
        virtual void LateUpdate() {}  // Called after all Update calls
        virtual void OnDestroy() {}   // Called when component is destroyed
        virtual void OnEnable() {}    // Called when component is enabled
        virtual void OnDisable() {}   // Called when component is disabled

        // Editor
        virtual void OnInspectorGUI() {} // Override to draw custom inspector
        virtual const char* GetTypeName() const { return "Component"; }

        void SetEnabled(bool value) {
            if (enabled != value) {
                enabled = value;
                if (enabled) OnEnable();
                else OnDisable();
            }
        }
        bool IsEnabled() const { return enabled; }

        GameObject* gameObject = nullptr;

        friend class GameObject;

    protected:
        bool enabled = true;
        bool started = false;
    };
}
