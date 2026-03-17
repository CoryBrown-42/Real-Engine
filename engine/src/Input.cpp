#include "Input.h"

namespace RealEngine {

    Input::Input() {}

    void Input::Init(GLFWwindow* win) {
        window = win;
        glfwSetWindowUserPointer(window, this);
        glfwSetKeyCallback(window, KeyCallback);
        glfwSetMouseButtonCallback(window, MouseButtonCallback);
        glfwSetCursorPosCallback(window, CursorPosCallback);
        glfwSetScrollCallback(window, ScrollCallback);
    }

    void Input::Update() {
        // Snapshot previous state
        previousKeys = currentKeys;
        previousMouseButtons = currentMouseButtons;
        keyDownThisFrame.clear();
        keyUpThisFrame.clear();
        mouseDownThisFrame.clear();
        mouseUpThisFrame.clear();

        // Compute mouse delta
        if (firstMouse) {
            lastMousePosition = mousePosition;
            firstMouse = false;
        }
        mouseDelta = mousePosition - lastMousePosition;
        lastMousePosition = mousePosition;

        scrollDelta = accumulatedScroll;
        accumulatedScroll = 0.0f;
    }

    bool Input::GetKey(KeyCode key) const {
        auto it = currentKeys.find(static_cast<int>(key));
        return it != currentKeys.end() && it->second;
    }

    bool Input::GetKeyDown(KeyCode key) const {
        auto it = keyDownThisFrame.find(static_cast<int>(key));
        return it != keyDownThisFrame.end() && it->second;
    }

    bool Input::GetKeyUp(KeyCode key) const {
        auto it = keyUpThisFrame.find(static_cast<int>(key));
        return it != keyUpThisFrame.end() && it->second;
    }

    bool Input::GetMouseButton(MouseButton button) const {
        auto it = currentMouseButtons.find(static_cast<int>(button));
        return it != currentMouseButtons.end() && it->second;
    }

    bool Input::GetMouseButtonDown(MouseButton button) const {
        auto it = mouseDownThisFrame.find(static_cast<int>(button));
        return it != mouseDownThisFrame.end() && it->second;
    }

    bool Input::GetMouseButtonUp(MouseButton button) const {
        auto it = mouseUpThisFrame.find(static_cast<int>(button));
        return it != mouseUpThisFrame.end() && it->second;
    }

    void Input::SetCursorMode(bool locked) {
        cursorLocked = locked;
        glfwSetInputMode(window, GLFW_CURSOR, locked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }

    void Input::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
        if (!input || key < 0) return;

        if (action == GLFW_PRESS) {
            input->currentKeys[key] = true;
            input->keyDownThisFrame[key] = true;
        } else if (action == GLFW_RELEASE) {
            input->currentKeys[key] = false;
            input->keyUpThisFrame[key] = true;
        }
    }

    void Input::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
        Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
        if (!input) return;

        if (action == GLFW_PRESS) {
            input->currentMouseButtons[button] = true;
            input->mouseDownThisFrame[button] = true;
        } else if (action == GLFW_RELEASE) {
            input->currentMouseButtons[button] = false;
            input->mouseUpThisFrame[button] = true;
        }
    }

    void Input::CursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
        Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
        if (!input) return;
        input->mousePosition = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
    }

    void Input::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
        Input* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
        if (!input) return;
        input->accumulatedScroll += static_cast<float>(yoffset);
    }
}
