#pragma once

#include "Scene.h"
#include "Framebuffer.h"
#include "GizmoRenderer.h"
#include "Log.h"
#include <memory>
#include <string>
#include <vector>
#include <filesystem>

struct GLFWwindow;

namespace RealEngine {

    class EditorUI {
    public:
        EditorUI();
        ~EditorUI();

        void Init(GLFWwindow* window);
        void Begin();
        void End();

        void Draw(Scene& scene);

        // The engine sets this to the scene framebuffer's color attachment
        void SetSceneTextureID(unsigned int texID) { sceneTextureID = texID; }

        // Access selected object
        std::shared_ptr<GameObject> GetSelectedGameObject() const { return selectedGameObject; }
        void SetSelectedGameObject(std::shared_ptr<GameObject> go) { selectedGameObject = go; }

        // Play mode
        bool IsPlaying() const { return isPlaying; }
        bool IsPaused() const { return isPaused; }

        // Viewport info
        bool IsViewportFocused() const { return viewportFocused; }
        bool IsViewportHovered() const { return viewportHovered; }
        glm::vec2 GetViewportSize() const { return viewportSize; }

        // Gizmo mode
        GizmoMode GetGizmoMode() const { return gizmoMode; }
        void SetGizmoMode(GizmoMode mode) { gizmoMode = mode; }

        // Viewport picking - returns true if there's a pending pick request
        bool HasPickRequest() const { return pickRequested; }
        glm::vec2 GetPickPosition() const { return pickPosition; }
        glm::vec2 GetViewportMin() const { return viewportMin; }
        void ConsumePickRequest() { pickRequested = false; }

    private:
        // Panels
        void DrawMenuBar(Scene& scene);
        void DrawToolbar();
        void DrawHierarchyPanel(Scene& scene);
        void DrawInspectorPanel();
        void DrawConsolePanel();
        void DrawSceneViewport();
        void DrawStatsPanel();
        void DrawProjectPanel();
        void DrawGameViewport();

        // Helpers
        void DrawHierarchyNode(Scene& scene, std::shared_ptr<GameObject> go);
        void DrawTransformInspector(Transform& transform);
        void DrawComponentInspector(std::shared_ptr<Component> component);
        void DrawAddComponentMenu(std::shared_ptr<GameObject> go);
        void DrawDirectoryTree(const std::filesystem::path& path);

        // State
        std::shared_ptr<GameObject> selectedGameObject;
        bool isPlaying = false;
        bool isPaused = false;
        bool showConsole = true;
        bool showHierarchy = true;
        bool showInspector = true;
        bool showStats = true;
        bool showProject = true;
        bool showGameView = false;
        bool showDemoWindow = false;

        // Viewport
        unsigned int sceneTextureID = 0;
        glm::vec2 viewportSize = glm::vec2(0.0f);
        bool viewportFocused = false;
        bool viewportHovered = false;

        // Gizmo
        GizmoMode gizmoMode = GizmoMode::Translate;

        // Viewport picking
        bool pickRequested = false;
        glm::vec2 pickPosition = glm::vec2(0.0f);
        glm::vec2 viewportMin = glm::vec2(0.0f);

        // Console filter
        int consoleFilter = -1; // -1 = all, 0+ = specific LogLevel
        bool autoScrollConsole = true;

        // Project browser
        std::string currentProjectPath = "assets";

        // Docking layout
        bool firstFrame = true;
        void SetupDefaultDockLayout(unsigned int dockspaceId);
    };
}
