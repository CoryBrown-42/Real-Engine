#include "EditorUI.h"

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "ModelComponent.h"
#include "LightComponent.h"
#include "CameraComponent.h"
#include "ParticleSystem.h"
#include "Rigidbody.h"
#include "TimeManager.h"
#include "Input.h"
#include "SceneSerializer.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <sstream>

namespace RealEngine {

    EditorUI::EditorUI() {}
    EditorUI::~EditorUI() {}

    void EditorUI::Init(GLFWwindow* window) {
        // No longer creating our own framebuffer - Engine provides the scene texture
    }

    void EditorUI::Begin() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Enable docking
        static bool dockspaceOpen = true;
        static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_None;

        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("DockSpace", &dockspaceOpen, windowFlags);
        ImGui::PopStyleVar(3);

        // DockSpace
        ImGuiIO& io = ImGui::GetIO();
        if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable) {
            ImGuiID dockspaceId = ImGui::GetID("RealEngineDockspace");
            ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), dockspaceFlags);

            // Set up default layout on first frame
            if (firstFrame) {
                firstFrame = false;
                // Only build layout if no saved layout exists
                ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspaceId);
                if (!node || !node->IsSplitNode()) {
                    SetupDefaultDockLayout(dockspaceId);
                }
            }
        }
    }

    void EditorUI::End() {
        ImGui::End(); // DockSpace

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void EditorUI::Draw(Scene& scene) {
        DrawMenuBar(scene);
        DrawToolbar();

        if (showHierarchy) DrawHierarchyPanel(scene);
        if (showInspector) DrawInspectorPanel();
        if (showConsole) DrawConsolePanel();
        if (showStats) DrawStatsPanel();
        if (showProject) DrawProjectPanel();
        if (showGameView) DrawGameViewport();

        DrawSceneViewport();

        // Keyboard shortcuts for gizmo mode (when viewport focused)
        if (viewportFocused || viewportHovered) {
            auto& input = Input::GetInstance();
            if (input.GetKeyDown(KeyCode::W)) gizmoMode = GizmoMode::Translate;
            if (input.GetKeyDown(KeyCode::E)) gizmoMode = GizmoMode::Rotate;
            if (input.GetKeyDown(KeyCode::R)) gizmoMode = GizmoMode::Scale;
            // F to focus on selected object
            if (input.GetKeyDown(KeyCode::F) && selectedGameObject) {
                // Will be handled by EditorCamera in Engine.cpp
            }
            // Delete selected object
            if (input.GetKeyDown(KeyCode::Delete) && selectedGameObject) {
                scene.RemoveGameObject(selectedGameObject);
                selectedGameObject = nullptr;
            }
        }

        if (showDemoWindow) ImGui::ShowDemoWindow(&showDemoWindow);
    }

    // ==================== DEFAULT DOCK LAYOUT ====================
    void EditorUI::SetupDefaultDockLayout(unsigned int dockspaceId) {
        ImGui::DockBuilderRemoveNode(dockspaceId);
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspaceId, ImGui::GetMainViewport()->WorkSize);

        // Split: left panel (Hierarchy) | center+right
        ImGuiID dockLeft, dockCenterRight;
        ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Left, 0.18f, &dockLeft, &dockCenterRight);

        // Split center+right: center | right panel (Inspector)
        ImGuiID dockCenter, dockRight;
        ImGui::DockBuilderSplitNode(dockCenterRight, ImGuiDir_Right, 0.22f, &dockRight, &dockCenter);

        // Split center: top (Scene viewport) | bottom (Console/Project)
        ImGuiID dockCenterTop, dockBottom;
        ImGui::DockBuilderSplitNode(dockCenter, ImGuiDir_Down, 0.28f, &dockBottom, &dockCenterTop);

        // Split bottom: Console | Project side by side
        ImGuiID dockBottomLeft, dockBottomRight;
        ImGui::DockBuilderSplitNode(dockBottom, ImGuiDir_Right, 0.5f, &dockBottomRight, &dockBottomLeft);

        // Dock windows
        ImGui::DockBuilderDockWindow("Hierarchy", dockLeft);
        ImGui::DockBuilderDockWindow("Scene", dockCenterTop);
        ImGui::DockBuilderDockWindow("Game", dockCenterTop); // tabbed with Scene
        ImGui::DockBuilderDockWindow("Inspector", dockRight);
        ImGui::DockBuilderDockWindow("Stats", dockRight); // tabbed with Inspector
        ImGui::DockBuilderDockWindow("Console", dockBottomLeft);
        ImGui::DockBuilderDockWindow("Project", dockBottomRight);
        ImGui::DockBuilderDockWindow("##toolbar", dockCenterTop); // toolbar near viewport

        ImGui::DockBuilderFinish(dockspaceId);
    }

    // ==================== MENU BAR ====================
    void EditorUI::DrawMenuBar(Scene& scene) {
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("New Scene", "Ctrl+N")) {
                    // TODO: New scene
                }
                if (ImGui::MenuItem("Open Scene", "Ctrl+O")) {
                    // TODO: Open file dialog
                }
                if (ImGui::MenuItem("Save Scene", "Ctrl+S")) {
                    SceneSerializer serializer(&scene);
                    serializer.Serialize("scene.json");
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit")) {
                    // TODO: request window close
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Edit")) {
                if (ImGui::MenuItem("Undo", "Ctrl+Z")) {}
                if (ImGui::MenuItem("Redo", "Ctrl+Y")) {}
                ImGui::Separator();
                if (ImGui::MenuItem("Preferences")) {}
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("GameObject")) {
                if (ImGui::MenuItem("Create Empty")) {
                    auto go = std::make_shared<GameObject>("Empty");
                    scene.AddGameObject(go);
                    selectedGameObject = go;
                }
                ImGui::Separator();
                if (ImGui::BeginMenu("3D Object")) {
                    if (ImGui::MenuItem("Cube")) {
                        auto go = std::make_shared<GameObject>("Cube");
                        auto mc = std::make_shared<ModelComponent>("assets/models/cube.obj");
                        go->AddComponent(mc);
                        scene.AddGameObject(go);
                        selectedGameObject = go;
                    }
                    if (ImGui::MenuItem("Sphere")) {
                        auto go = std::make_shared<GameObject>("Sphere");
                        scene.AddGameObject(go);
                        selectedGameObject = go;
                    }
                    if (ImGui::MenuItem("Plane")) {
                        auto go = std::make_shared<GameObject>("Plane");
                        scene.AddGameObject(go);
                        selectedGameObject = go;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Light")) {
                    if (ImGui::MenuItem("Point Light")) {
                        auto go = std::make_shared<GameObject>("Point Light");
                        auto lc = std::make_shared<LightComponent>(glm::vec3(1.0f), 1.0f);
                        go->AddComponent(lc);
                        scene.AddGameObject(go);
                        selectedGameObject = go;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::MenuItem("Camera")) {
                    auto go = std::make_shared<GameObject>("Camera");
                    auto cc = std::make_shared<CameraComponent>();
                    go->AddComponent(cc);
                    scene.AddGameObject(go);
                    selectedGameObject = go;
                }
                if (ImGui::MenuItem("Particle System")) {
                    auto go = std::make_shared<GameObject>("Particle System");
                    auto ps = std::make_shared<ParticleSystem>();
                    go->AddComponent(ps);
                    ps->Play();
                    scene.AddGameObject(go);
                    selectedGameObject = go;
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Window")) {
                ImGui::MenuItem("Hierarchy", nullptr, &showHierarchy);
                ImGui::MenuItem("Inspector", nullptr, &showInspector);
                ImGui::MenuItem("Console", nullptr, &showConsole);
                ImGui::MenuItem("Stats", nullptr, &showStats);
                ImGui::MenuItem("Project", nullptr, &showProject);
                ImGui::MenuItem("Game View", nullptr, &showGameView);
                ImGui::Separator();
                ImGui::MenuItem("ImGui Demo", nullptr, &showDemoWindow);
                ImGui::EndMenu();
            }

            ImGui::EndMenuBar();
        }
    }

    // ==================== TOOLBAR ====================
    void EditorUI::DrawToolbar() {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 2));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(2, 0));
        ImGui::Begin("##toolbar", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        float size = ImGui::GetWindowHeight() - 4.0f;

        // Gizmo mode buttons (left side)
        auto gizmoButton = [&](const char* label, GizmoMode mode) {
            bool selected = (gizmoMode == mode);
            if (selected) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
            }
            if (ImGui::Button(label, ImVec2(size * 1.5f, size))) {
                gizmoMode = mode;
            }
            if (selected) {
                ImGui::PopStyleColor();
            }
        };

        gizmoButton("Move", GizmoMode::Translate);
        ImGui::SameLine();
        gizmoButton("Rot", GizmoMode::Rotate);
        ImGui::SameLine();
        gizmoButton("Scl", GizmoMode::Scale);

        // Play/pause (center)
        ImGui::SameLine();
        ImGui::SetCursorPosX((ImGui::GetWindowContentRegionMax().x * 0.5f) - (size * 1.5f));

        if (!isPlaying) {
            if (ImGui::Button("Play", ImVec2(size * 2, size))) {
                isPlaying = true;
                isPaused = false;
                RE_LOG_INFO("Entered Play Mode");
            }
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.15f, 0.15f, 1.0f));
            if (ImGui::Button("Stop", ImVec2(size * 2, size))) {
                isPlaying = false;
                isPaused = false;
                RE_LOG_INFO("Exited Play Mode");
            }
            ImGui::PopStyleColor();
        }

        ImGui::SameLine();
        if (isPlaying) {
            if (ImGui::Button(isPaused ? "Resume" : "Pause", ImVec2(size * 2, size))) {
                isPaused = !isPaused;
            }
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
    }

    // ==================== HIERARCHY ====================
    void EditorUI::DrawHierarchyPanel(Scene& scene) {
        ImGui::Begin("Hierarchy");

        // Search
        static char searchBuf[256] = "";
        ImGui::InputTextWithHint("##search", "Search...", searchBuf, sizeof(searchBuf));

        std::string searchStr(searchBuf);

        // Right-click context menu on empty space
        if (ImGui::BeginPopupContextWindow("HierarchyContext", ImGuiPopupFlags_NoOpenOverItems | ImGuiPopupFlags_MouseButtonRight)) {
            if (ImGui::MenuItem("Create Empty")) {
                auto go = std::make_shared<GameObject>("Empty");
                scene.AddGameObject(go);
                selectedGameObject = go;
            }
            ImGui::EndPopup();
        }

        for (const auto& go : scene.GetGameObjects()) {
            // Skip children (they're drawn by their parent)
            if (go->GetParent()) continue;

            // Filter
            if (!searchStr.empty() && go->name.find(searchStr) == std::string::npos) continue;

            DrawHierarchyNode(scene, go);
        }

        // Deselect when clicking empty space
        if (ImGui::IsMouseDown(0) && ImGui::IsWindowHovered()) {
            selectedGameObject = nullptr;
        }

        ImGui::End();
    }

    void EditorUI::DrawHierarchyNode(Scene& scene, std::shared_ptr<GameObject> go) {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

        bool hasChildren = !go->GetChildren().empty();
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf;

        if (selectedGameObject == go) flags |= ImGuiTreeNodeFlags_Selected;

        // Dim inactive objects
        if (!go->IsActive()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        }

        bool opened = ImGui::TreeNodeEx((void*)(intptr_t)go->uuid.GetValue(), flags, "%s", go->name.c_str());

        if (!go->IsActive()) {
            ImGui::PopStyleColor();
        }

        if (ImGui::IsItemClicked()) {
            selectedGameObject = go;
        }

        // Context menu
        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Create Child")) {
                auto child = std::make_shared<GameObject>("Child");
                child->SetParent(go);
                scene.AddGameObject(child);
                selectedGameObject = child;
            }
            if (ImGui::MenuItem("Duplicate")) {
                auto dup = std::make_shared<GameObject>(go->name + " (Copy)");
                dup->transform.position = go->transform.position + glm::vec3(1, 0, 0);
                scene.AddGameObject(dup);
                selectedGameObject = dup;
            }
            if (ImGui::MenuItem("Delete")) {
                scene.RemoveGameObject(go);
                if (selectedGameObject == go) selectedGameObject = nullptr;
            }
            ImGui::Separator();
            bool active = go->IsActive();
            if (ImGui::MenuItem(active ? "Deactivate" : "Activate")) {
                go->SetActive(!active);
            }
            ImGui::EndPopup();
        }

        // Drag and drop for reparenting
        if (ImGui::BeginDragDropSource()) {
            uint64_t uuid = go->uuid.GetValue();
            ImGui::SetDragDropPayload("GAMEOBJECT", &uuid, sizeof(uint64_t));
            ImGui::Text("%s", go->name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT")) {
                uint64_t droppedUUID = *(uint64_t*)payload->Data;
                auto droppedGO = scene.FindByUUID(droppedUUID);
                if (droppedGO && droppedGO != go) {
                    droppedGO->SetParent(go);
                }
            }
            ImGui::EndDragDropTarget();
        }

        if (opened) {
            for (const auto& child : go->GetChildren()) {
                DrawHierarchyNode(scene, child);
            }
            ImGui::TreePop();
        }
    }

    // ==================== INSPECTOR ====================
    void EditorUI::DrawInspectorPanel() {
        ImGui::Begin("Inspector");

        if (!selectedGameObject) {
            ImGui::TextDisabled("No object selected");
            ImGui::End();
            return;
        }

        auto& go = selectedGameObject;

        // Active checkbox + Name
        bool active = go->IsActive();
        if (ImGui::Checkbox("##active", &active)) {
            go->SetActive(active);
        }
        ImGui::SameLine();

        char nameBuf[256];
        strncpy(nameBuf, go->name.c_str(), sizeof(nameBuf) - 1);
        nameBuf[sizeof(nameBuf) - 1] = '\0';
        if (ImGui::InputText("##name", nameBuf, sizeof(nameBuf))) {
            go->name = nameBuf;
        }

        // Tag and Layer
        char tagBuf[128];
        strncpy(tagBuf, go->tag.c_str(), sizeof(tagBuf) - 1);
        tagBuf[sizeof(tagBuf) - 1] = '\0';
        ImGui::Text("Tag:");
        ImGui::SameLine();
        if (ImGui::InputText("##tag", tagBuf, sizeof(tagBuf))) {
            go->tag = tagBuf;
        }

        ImGui::Text("Layer: %d", go->layer);
        ImGui::SameLine();
        ImGui::Checkbox("Static", &go->isStatic);

        ImGui::Separator();

        // Transform
        DrawTransformInspector(go->transform);

        ImGui::Separator();

        // Components
        for (auto& comp : go->GetAllComponents()) {
            ImGui::PushID(comp.get());

            bool compEnabled = comp->IsEnabled();
            bool headerOpen = ImGui::CollapsingHeader(comp->GetTypeName(), ImGuiTreeNodeFlags_DefaultOpen);

            // Enabled toggle on header
            ImGui::SameLine(ImGui::GetWindowWidth() - 50);
            if (ImGui::Checkbox("##compEnabled", &compEnabled)) {
                comp->SetEnabled(compEnabled);
            }

            if (headerOpen) {
                DrawComponentInspector(comp);
            }

            // Context menu for component
            if (ImGui::BeginPopupContextItem("CompContext")) {
                if (ImGui::MenuItem("Remove Component")) {
                    go->RemoveComponent(comp);
                    ImGui::EndPopup();
                    ImGui::PopID();
                    break;
                }
                if (ImGui::MenuItem("Reset")) {
                    // TODO: reset component to defaults
                }
                ImGui::EndPopup();
            }

            ImGui::PopID();
        }

        ImGui::Separator();
        DrawAddComponentMenu(go);

        ImGui::End();
    }

    void EditorUI::DrawTransformInspector(Transform& t) {
        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            glm::vec3 pos = t.position;
            glm::vec3 euler = t.GetEulerAngles();
            glm::vec3 scl = t.scale;

            ImGui::Text("Position");
            if (ImGui::DragFloat3("##pos", glm::value_ptr(pos), 0.1f)) {
                t.position = pos;
                t.SetDirty();
            }

            ImGui::Text("Rotation");
            if (ImGui::DragFloat3("##rot", glm::value_ptr(euler), 0.5f)) {
                t.SetEulerAngles(euler);
            }

            ImGui::Text("Scale");
            if (ImGui::DragFloat3("##scl", glm::value_ptr(scl), 0.05f, 0.001f, 100.0f)) {
                t.scale = scl;
                t.SetDirty();
            }

            if (ImGui::Button("Reset")) {
                t.position = glm::vec3(0.0f);
                t.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
                t.scale = glm::vec3(1.0f);
                t.SetDirty();
            }
        }
    }

    void EditorUI::DrawComponentInspector(std::shared_ptr<Component> component) {
        // LightComponent
        auto lightComp = std::dynamic_pointer_cast<LightComponent>(component);
        if (lightComp) {
            glm::vec3 color = lightComp->GetColor();
            float intensity = lightComp->GetIntensity();
            if (ImGui::ColorEdit3("Color", glm::value_ptr(color))) {
                lightComp->SetColor(color);
            }
            if (ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 100.0f)) {
                lightComp->SetIntensity(intensity);
            }
            return;
        }

        // CameraComponent
        auto camComp = std::dynamic_pointer_cast<CameraComponent>(component);
        if (camComp) {
            float fov = camComp->GetCamera().GetFOV();
            ImGui::DragFloat("FOV", &fov, 0.5f, 1.0f, 179.0f);
            camComp->GetCamera().SetFOV(fov);
            ImGui::Text("Camera Position: %.1f, %.1f, %.1f",
                camComp->GetCamera().GetPosition().x,
                camComp->GetCamera().GetPosition().y,
                camComp->GetCamera().GetPosition().z);
            return;
        }

        // ParticleSystem
        auto particleSys = std::dynamic_pointer_cast<ParticleSystem>(component);
        if (particleSys) {
            ImGui::Text("Active Particles: %d", particleSys->GetActiveParticleCount());

            if (ImGui::Button(particleSys->IsPlaying() ? "Stop" : "Play")) {
                if (particleSys->IsPlaying()) particleSys->Stop();
                else particleSys->Play();
            }
            ImGui::SameLine();
            if (ImGui::Button("Clear")) particleSys->Clear();

            auto& s = particleSys->settings;
            ImGui::DragFloat("Emission Rate", &s.emissionRate, 1.0f, 0.0f, 1000.0f);
            ImGui::DragInt("Max Particles", &s.maxParticles, 10, 1, 100000);
            ImGui::DragFloat2("Lifetime", &s.minLifetime, 0.1f, 0.01f, 60.0f);
            ImGui::DragFloat2("Speed", &s.minSpeed, 0.1f, 0.0f, 100.0f);
            ImGui::DragFloat("Start Size", &s.startSize, 0.01f, 0.001f, 10.0f);
            ImGui::DragFloat("End Size", &s.endSize, 0.01f, 0.0f, 10.0f);
            ImGui::ColorEdit4("Start Color", glm::value_ptr(s.startColor));
            ImGui::ColorEdit4("End Color", glm::value_ptr(s.endColor));
            ImGui::DragFloat("Gravity Modifier", &s.gravityModifier, 0.01f, -10.0f, 10.0f);
            ImGui::Checkbox("Size Over Lifetime", &s.sizeOverLifetime);
            ImGui::Checkbox("Color Over Lifetime", &s.colorOverLifetime);
            return;
        }

        // ModelComponent
        auto modelComp = std::dynamic_pointer_cast<ModelComponent>(component);
        if (modelComp) {
            ImGui::Text("Model Component");
            // TODO: Show model path, material assignment
            return;
        }

        // Rigidbody
        auto rbComp = std::dynamic_pointer_cast<Rigidbody>(component);
        if (rbComp) {
            ImGui::Text("Rigidbody");
            // TODO: Mass, drag, constraints
            return;
        }

        // Generic - let component draw its own inspector
        component->OnInspectorGUI();
    }

    void EditorUI::DrawAddComponentMenu(std::shared_ptr<GameObject> go) {
        if (ImGui::Button("Add Component", ImVec2(-1, 0))) {
            ImGui::OpenPopup("AddComponentPopup");
        }

        if (ImGui::BeginPopup("AddComponentPopup")) {
            if (ImGui::MenuItem("Light")) {
                go->AddComponent(std::make_shared<LightComponent>(glm::vec3(1.0f), 1.0f));
            }
            if (ImGui::MenuItem("Camera")) {
                go->AddComponent(std::make_shared<CameraComponent>());
            }
            if (ImGui::MenuItem("Particle System")) {
                auto ps = std::make_shared<ParticleSystem>();
                go->AddComponent(ps);
                ps->Play();
            }
            if (ImGui::MenuItem("Model")) {
                go->AddComponent(std::make_shared<ModelComponent>("assets/models/cube.obj"));
            }
            ImGui::EndPopup();
        }
    }

    // ==================== CONSOLE ====================
    void EditorUI::DrawConsolePanel() {
        ImGui::Begin("Console");

        // Filter bar
        if (ImGui::Button("Clear")) {
            Log::GetInstance().Clear();
        }
        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &autoScrollConsole);
        ImGui::SameLine();

        const char* filterLabels[] = { "All", "Trace", "Debug", "Info", "Warn", "Error", "Fatal" };
        // consoleFilter: -1 = All, 0 = Trace, 1 = Debug, etc.
        int comboIdx = consoleFilter + 1; // map -1->0, 0->1, etc.
        ImGui::SetNextItemWidth(100);
        if (ImGui::Combo("##filter", &comboIdx, filterLabels, 7)) {
            consoleFilter = comboIdx - 1;
        }

        ImGui::Separator();

        ImGui::BeginChild("ConsoleScroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        const auto& messages = Log::GetInstance().GetMessages();
        for (const auto& msg : messages) {
            if (consoleFilter >= 0 && static_cast<int>(msg.level) < consoleFilter) continue;

            ImVec4 color;
            switch (msg.level) {
                case LogLevel::Trace: color = ImVec4(0.5f, 0.5f, 0.5f, 1.0f); break;
                case LogLevel::Debug: color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f); break;
                case LogLevel::Info:  color = ImVec4(0.2f, 0.8f, 0.2f, 1.0f); break;
                case LogLevel::Warn:  color = ImVec4(1.0f, 0.9f, 0.2f, 1.0f); break;
                case LogLevel::Error: color = ImVec4(1.0f, 0.3f, 0.3f, 1.0f); break;
                case LogLevel::Fatal: color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); break;
                default: color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); break;
            }

            ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextWrapped("[%s] %s", msg.timestamp.c_str(), msg.message.c_str());
            ImGui::PopStyleColor();
        }

        if (autoScrollConsole && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
            ImGui::SetScrollHereY(1.0f);
        }

        ImGui::EndChild();
        ImGui::End();
    }

    // ==================== SCENE VIEWPORT ====================
    void EditorUI::DrawSceneViewport() {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("Scene");

        viewportFocused = ImGui::IsWindowFocused();
        viewportHovered = ImGui::IsWindowHovered();

        ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
        viewportSize = { viewportPanelSize.x, viewportPanelSize.y };

        // Track viewport origin for mouse picking
        ImVec2 cursorPos = ImGui::GetCursorScreenPos();
        viewportMin = { cursorPos.x, cursorPos.y };

        if (sceneTextureID && viewportSize.x > 0 && viewportSize.y > 0) {
            ImGui::Image((ImTextureID)(intptr_t)sceneTextureID,
                ImVec2(viewportSize.x, viewportSize.y),
                ImVec2(0, 1), ImVec2(1, 0));

            // Left-click in viewport = object picking (only when not right-clicking for camera)
            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                ImVec2 mousePos = ImGui::GetMousePos();
                pickPosition = glm::vec2(mousePos.x - cursorPos.x, mousePos.y - cursorPos.y);
                pickRequested = true;
            }
        } else {
            ImGui::TextDisabled("Scene viewport not available");
        }

        // Drop target for drag-and-drop from Project panel
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH")) {
                const char* path = (const char*)payload->Data;
                RE_LOG_INFO(std::string("Dropped asset: ") + path);
            }
            ImGui::EndDragDropTarget();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    // ==================== GAME VIEWPORT ====================
    void EditorUI::DrawGameViewport() {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("Game");

        ImVec2 size = ImGui::GetContentRegionAvail();
        if (sceneTextureID && size.x > 0 && size.y > 0) {
            ImGui::Image((ImTextureID)(intptr_t)sceneTextureID,
                ImVec2(size.x, size.y),
                ImVec2(0, 1), ImVec2(1, 0));
        } else {
            ImGui::TextDisabled("No game camera active");
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    // ==================== STATS ====================
    void EditorUI::DrawStatsPanel() {
        ImGui::Begin("Stats");

        ImGui::Text("FPS: %d", Time::GetInstance().GetFPS());
        ImGui::Text("Frame Time: %.3f ms", Time::GetInstance().GetDeltaTime() * 1000.0f);

        float timeScale = Time::GetInstance().GetTimeScale();
        if (ImGui::SliderFloat("Time Scale", &timeScale, 0.0f, 5.0f)) {
            Time::GetInstance().SetTimeScale(timeScale);
        }

        ImGui::Separator();
        ImGui::Text("Gizmo Mode: %s",
            gizmoMode == GizmoMode::Translate ? "Translate (W)" :
            gizmoMode == GizmoMode::Rotate    ? "Rotate (E)" :
                                                "Scale (R)");

        ImGui::Separator();
        ImGui::Text("Play Mode: %s", isPlaying ? (isPaused ? "Paused" : "Playing") : "Stopped");

        ImGui::End();
    }

    // ==================== PROJECT ====================
    void EditorUI::DrawProjectPanel() {
        ImGui::Begin("Project");

        // Breadcrumb path
        ImGui::Text("Path: %s", currentProjectPath.c_str());
        ImGui::SameLine();
        if (currentProjectPath != "assets" && ImGui::SmallButton("Up")) {
            std::filesystem::path p(currentProjectPath);
            if (p.has_parent_path() && p.parent_path().string() != ".") {
                currentProjectPath = p.parent_path().string();
            } else {
                currentProjectPath = "assets";
            }
        }

        ImGui::Separator();

        // Two-pane: left tree, right content grid
        ImGui::Columns(2, "ProjectColumns");
        static bool initialized = false;
        if (!initialized) {
            ImGui::SetColumnWidth(0, 200.0f);
            initialized = true;
        }

        // Left pane: directory tree
        ImGui::BeginChild("DirTree", ImVec2(0, 0), true);
        if (std::filesystem::exists("assets")) {
            DrawDirectoryTree(std::filesystem::path("assets"));
        } else {
            ImGui::TextDisabled("assets/ folder not found");
        }
        ImGui::EndChild();

        ImGui::NextColumn();

        // Right pane: contents of current directory
        ImGui::BeginChild("DirContent", ImVec2(0, 0), true);

        if (std::filesystem::exists(currentProjectPath) && std::filesystem::is_directory(currentProjectPath)) {
            for (auto& entry : std::filesystem::directory_iterator(currentProjectPath)) {
                std::string name = entry.path().filename().string();
                bool isDir = entry.is_directory();

                if (isDir) {
                    if (ImGui::Selectable(("[ ] " + name).c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
                        if (ImGui::IsMouseDoubleClicked(0)) {
                            currentProjectPath = entry.path().string();
                        }
                    }
                } else {
                    // File icon based on extension
                    std::string ext = entry.path().extension().string();
                    std::string icon = "  ";
                    if (ext == ".obj" || ext == ".fbx" || ext == ".gltf") icon = "3D";
                    else if (ext == ".png" || ext == ".jpg" || ext == ".bmp") icon = "TX";
                    else if (ext == ".glsl" || ext == ".vert" || ext == ".frag") icon = "SH";
                    else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg") icon = "AU";
                    else if (ext == ".json" || ext == ".scene") icon = "SC";

                    ImGui::Selectable(("[" + icon + "] " + name).c_str());

                    // Drag source for assets
                    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
                        std::string path = entry.path().string();
                        ImGui::SetDragDropPayload("ASSET_PATH", path.c_str(), path.size() + 1);
                        ImGui::Text("%s", name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    // Tooltip with file info
                    if (ImGui::IsItemHovered()) {
                        ImGui::BeginTooltip();
                        ImGui::Text("%s", entry.path().string().c_str());
                        if (entry.is_regular_file()) {
                            auto fileSize = entry.file_size();
                            if (fileSize < 1024)
                                ImGui::Text("Size: %llu bytes", (unsigned long long)fileSize);
                            else if (fileSize < 1024 * 1024)
                                ImGui::Text("Size: %.1f KB", fileSize / 1024.0f);
                            else
                                ImGui::Text("Size: %.1f MB", fileSize / (1024.0f * 1024.0f));
                        }
                        ImGui::EndTooltip();
                    }
                }
            }
        }

        ImGui::EndChild();
        ImGui::Columns(1);

        ImGui::End();
    }

    void EditorUI::DrawDirectoryTree(const std::filesystem::path& path) {
        std::string name = path.filename().string();
        
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        
        // Check if this dir has subdirectories
        bool hasSubdirs = false;
        if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
            for (auto& entry : std::filesystem::directory_iterator(path)) {
                if (entry.is_directory()) { hasSubdirs = true; break; }
            }
        }
        if (!hasSubdirs) flags |= ImGuiTreeNodeFlags_Leaf;

        // Highlight current path
        if (currentProjectPath == path.string()) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        bool opened = ImGui::TreeNodeEx(name.c_str(), flags);

        if (ImGui::IsItemClicked()) {
            currentProjectPath = path.string();
        }

        if (opened) {
            if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
                for (auto& entry : std::filesystem::directory_iterator(path)) {
                    if (entry.is_directory()) {
                        DrawDirectoryTree(entry.path());
                    }
                }
            }
            ImGui::TreePop();
        }
    }
}
