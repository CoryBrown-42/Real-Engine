#include "Engine.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "NodeEditor.h"
#include "Renderer.h"
#include "Camera.h"
#include "Scene.h"
#include "GameObject.h"
#include "ModelComponent.h"
#include "LightComponent.h"
#include "CameraComponent.h"
#include "Physics.h"
#include "Rigidbody.h"
#include "Input.h"
#include "TimeManager.h"
#include "Log.h"
#include "EditorUI.h"
#include "Framebuffer.h"
#include "EditorCamera.h"
#include "GridRenderer.h"
#include "GizmoRenderer.h"
#include "SkyboxRenderer.h"
#include "ObjectPicker.h"
#include "PostProcessing.h"

#include <iostream>

namespace RealEngine {

    Engine::Engine() {
    }

    Engine::~Engine() {
    }

    void Engine::run() {
        GLFWwindow* window;

        if (!glfwInit()) {
            std::cerr << "FATAL: glfwInit() failed" << std::endl;
            return;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        window = glfwCreateWindow(1600, 900, "RealEngine Editor", NULL, NULL);
        if (!window)
        {
            std::cerr << "FATAL: glfwCreateWindow() failed" << std::endl;
            glfwTerminate();
            return;
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1); // VSync

        if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress))
        {
            std::cerr << "FATAL: gladLoadGL() failed" << std::endl;
            return;
        }

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;    // Enable Docking
        io.ConfigWindowsMoveFromTitleBarOnly = true;

        // Style - Dark theme with custom accent colors
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 4.0f;
        style.FrameRounding = 2.0f;
        style.GrabRounding = 2.0f;
        style.TabRounding = 4.0f;
        style.ScrollbarRounding = 4.0f;
        style.WindowBorderSize = 1.0f;
        style.FrameBorderSize = 0.0f;
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.22f, 0.22f, 0.22f, 1.0f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.30f, 0.30f, 1.0f);
        style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.15f, 0.50f, 0.75f, 1.0f);
        style.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
        style.Colors[ImGuiCol_TabHovered] = ImVec4(0.38f, 0.38f, 0.38f, 1.0f);
        style.Colors[ImGuiCol_TabActive] = ImVec4(0.28f, 0.28f, 0.28f, 1.0f);
        style.Colors[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 330");

        // Initialize systems
        Physics::GetInstance().Init();
        Input::GetInstance().Init(window);

        // Editor
        EditorUI editorUI;
        editorUI.Init(window);

        NodeEditor nodeEditor;
        Renderer renderer;
        renderer.Init();
        Scene scene("Default Scene");

        // Editor systems
        EditorCamera editorCamera;
        GridRenderer gridRenderer;
        gridRenderer.Init();
        GizmoRenderer gizmoRenderer;
        gizmoRenderer.Init();
        SkyboxRenderer skyboxRenderer;
        skyboxRenderer.Init();
        ObjectPicker objectPicker;
        objectPicker.Init();
        PostProcessing postProcessing;
        postProcessing.Init(1280, 720);

        // Scene viewport framebuffer
        FramebufferSpec fbSpec;
        fbSpec.width = 1280;
        fbSpec.height = 720;
        Framebuffer sceneFramebuffer(fbSpec);

        // Default scene setup
        auto cube = std::make_shared<GameObject>("Cube");
        cube->transform.position = glm::vec3(0.0f, 2.0f, 0.0f);
        auto model = std::make_shared<ModelComponent>("assets/models/cube.obj");
        btCollisionShape* cubeShape = new btBoxShape(btVector3(0.5f, 0.5f, 0.5f));
        auto rb = std::make_shared<Rigidbody>(1.0f, cubeShape);
        cube->AddComponent(model);
        cube->AddComponent(rb);
        scene.AddGameObject(cube);

        auto ground = std::make_shared<GameObject>("Ground");
        btCollisionShape* groundShape = new btStaticPlaneShape(btVector3(0, 1, 0), 0);
        auto groundRb = std::make_shared<Rigidbody>(0.0f, groundShape);
        ground->AddComponent(groundRb);
        scene.AddGameObject(ground);

        auto light = std::make_shared<GameObject>("Directional Light");
        auto lightComponent = std::make_shared<LightComponent>(glm::vec3(1.0f, 0.95f, 0.9f), 1.5f);
        light->AddComponent(lightComponent);
        light->transform.position = glm::vec3(2.0f, 4.0f, 3.0f);
        scene.AddGameObject(light);

        auto cameraGO = std::make_shared<GameObject>("Main Camera");
        cameraGO->transform.position = glm::vec3(0.0f, 2.0f, 5.0f);
        auto cameraComponent = std::make_shared<CameraComponent>();
        cameraGO->AddComponent(cameraComponent);
        scene.AddGameObject(cameraGO);

        RE_LOG_INFO("RealEngine initialized successfully");
        RE_LOG_INFO("OpenGL Version: " + std::string((const char*)glGetString(GL_VERSION)));
        RE_LOG_INFO("GPU: " + std::string((const char*)glGetString(GL_RENDERER)));

        scene.Start();

        while (!glfwWindowShouldClose(window))
        {
            float currentFrameTime = (float)glfwGetTime();
            Time::GetInstance().Update(currentFrameTime);
            float deltaTime = Time::GetInstance().GetDeltaTime();

            glfwPollEvents();
            Input::GetInstance().Update();

            // Update editor camera (only when viewport is hovered/focused)
            if (editorUI.IsViewportHovered() || editorUI.IsViewportFocused()) {
                editorCamera.Update(deltaTime);
            }

            // Resize framebuffer to match viewport
            glm::vec2 vpSize = editorUI.GetViewportSize();
            if (vpSize.x > 0 && vpSize.y > 0) {
                if (sceneFramebuffer.GetWidth() != (int)vpSize.x ||
                    sceneFramebuffer.GetHeight() != (int)vpSize.y) {
                    sceneFramebuffer.Resize((int)vpSize.x, (int)vpSize.y);
                    postProcessing.Resize((int)vpSize.x, (int)vpSize.y);
                    editorCamera.GetCamera().SetAspectRatio(vpSize.x / vpSize.y);
                    editorCamera.GetCamera().Update();
                }
            }

            // Fixed update loop (physics) - only in play mode
            if (editorUI.IsPlaying() && !editorUI.IsPaused()) {
                while (Time::GetInstance().ShouldRunFixedUpdate()) {
                    Physics::GetInstance().Update(Time::GetInstance().GetFixedDeltaTime());
                    scene.FixedUpdate();
                    Time::GetInstance().ConsumeFixedTime();
                }
                scene.Update();
                scene.LateUpdate();
            }

            // ---- Render scene to framebuffer ----
            sceneFramebuffer.Bind();
            glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // Use editor camera for scene view
            const Camera& activeCam = editorCamera.GetCamera();
            renderer.Draw(scene, activeCam);

            // Re-bind scene framebuffer (shadow pass changes the bound FBO)
            sceneFramebuffer.Bind();

            // Draw skybox (renders at depth=1.0 behind everything)
            skyboxRenderer.Draw(activeCam);

            // Draw grid
            gridRenderer.Draw(activeCam);

            // Draw gizmos for selected object
            auto selected = editorUI.GetSelectedGameObject();
            if (selected) {
                glm::vec3 pos = selected->transform.GetWorldPosition();
                switch (editorUI.GetGizmoMode()) {
                    case GizmoMode::Translate:
                        gizmoRenderer.DrawTranslateGizmo(activeCam, pos);
                        break;
                    case GizmoMode::Rotate:
                        gizmoRenderer.DrawRotateGizmo(activeCam, pos);
                        break;
                    case GizmoMode::Scale:
                        gizmoRenderer.DrawScaleGizmo(activeCam, pos);
                        break;
                }
            }

            sceneFramebuffer.Unbind();

            // ---- Post-Processing ----
            postProcessing.Process(sceneFramebuffer.GetColorAttachment());

            // ---- Object Picking ----
            if (editorUI.HasPickRequest()) {
                glm::vec2 pickPos = editorUI.GetPickPosition();
                editorUI.ConsumePickRequest();

                // Resize picker FBO if needed
                objectPicker.Resize((int)vpSize.x, (int)vpSize.y);
                objectPicker.RenderObjectIDs(scene, activeCam);

                int pickedID = objectPicker.Pick((int)pickPos.x, (int)pickPos.y);
                const auto& gameObjects = scene.GetGameObjects();
                if (pickedID >= 0 && pickedID < (int)gameObjects.size()) {
                    editorUI.SetSelectedGameObject(gameObjects[pickedID]);
                } else {
                    editorUI.SetSelectedGameObject(nullptr);
                }
            }

            // Pass post-processed texture to editor UI
            editorUI.SetSceneTextureID(postProcessing.GetOutputTexture());

            // ---- Draw Editor UI ----
            int displayW, displayH;
            glfwGetFramebufferSize(window, &displayW, &displayH);
            glViewport(0, 0, displayW, displayH);
            glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            editorUI.Begin();
            editorUI.Draw(scene);
            nodeEditor.Draw();
            editorUI.End();

            glfwSwapBuffers(window);
        }

        Physics::GetInstance().Shutdown();

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        glfwTerminate();
    }
}
