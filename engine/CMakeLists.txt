# RealEngine Engine

include(vendor.cmake)

add_library(RealEngine
    src/Engine.h
    src/Engine.cpp
    src/Node.h
    src/NodeEditor.h
    src/NodeEditor.cpp
    src/Renderer.h
    src/Renderer.cpp
    src/Camera.h
    src/Camera.cpp
    src/GameObject.h
    src/GameObject.cpp
    src/Component.h
    src/Scene.h
    src/Scene.cpp
    src/Mesh.h
    src/Mesh.cpp
    src/Model.h
    src/Model.cpp
    src/ModelComponent.h
    src/ModelComponent.cpp
    src/AddNode.h
    src/LightComponent.h
    src/LightComponent.cpp
    src/CameraComponent.h
    src/CameraComponent.cpp
    src/Physics.h
    src/Physics.cpp
    src/Rigidbody.h
    src/Rigidbody.cpp
    src/FloatNode.h
    src/PrintNode.h
    # New systems
    src/Transform.h
    src/Transform.cpp
    src/UUID.h
    src/Input.h
    src/Input.cpp
    src/Event.h
    src/Log.h
    src/Log.cpp
    src/TimeManager.h
    src/TimeManager.cpp
    src/Shader.h
    src/Shader.cpp
    src/Texture.h
    src/Texture.cpp
    src/Material.h
    src/Material.cpp
    src/Framebuffer.h
    src/Framebuffer.cpp
    src/ResourceManager.h
    src/ResourceManager.cpp
    src/AudioSystem.h
    src/AudioSystem.cpp
    src/ParticleSystem.h
    src/ParticleSystem.cpp
    src/SceneSerializer.h
    src/SceneSerializer.cpp
    src/EditorUI.h
    src/EditorUI.cpp
    # Editor rendering
    src/EditorCamera.h
    src/EditorCamera.cpp
    src/GridRenderer.h
    src/GridRenderer.cpp
    src/GizmoRenderer.h
    src/GizmoRenderer.cpp
    src/SkyboxRenderer.h
    src/SkyboxRenderer.cpp
    src/ShadowMap.h
    src/ShadowMap.cpp
    src/ObjectPicker.h
    src/ObjectPicker.cpp
    src/PostProcessing.h
    src/PostProcessing.cpp
)

target_include_directories(RealEngine PUBLIC
    src
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/stb
    $<TARGET_PROPERTY:Glad,INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:ImGui,INCLUDE_DIRECTORIES>
)

target_link_libraries(RealEngine PUBLIC
    glfw
    OpenGL::GL
    Glad
    glm::glm
    ImGui
    assimp
    bullet
)

target_compile_definitions(RealEngine PUBLIC GLM_ENABLE_EXPERIMENTAL IMGUI_DEFINE_MATH_OPERATORS)
