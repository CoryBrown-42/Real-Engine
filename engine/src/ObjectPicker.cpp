#include "ObjectPicker.h"
#include "ModelComponent.h"
#include "GameObject.h"
#include "Log.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

namespace RealEngine {

    static const char* pickVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

    static const char* pickFS = R"(
#version 330 core
out int FragColor;

uniform int objectID;

void main() {
    FragColor = objectID;
}
)";

    ObjectPicker::ObjectPicker() {}

    ObjectPicker::~ObjectPicker() {
        if (fbo) {
            glDeleteFramebuffers(1, &fbo);
            glDeleteTextures(1, &colorAttachment);
            glDeleteRenderbuffers(1, &depthAttachment);
        }
    }

    void ObjectPicker::Init(int w, int h) {
        width = w;
        height = h;

        pickShader = Shader(pickVS, pickFS);
        Invalidate();

        RE_LOG_INFO("Object picker initialized");
    }

    void ObjectPicker::Invalidate() {
        if (fbo) {
            glDeleteFramebuffers(1, &fbo);
            glDeleteTextures(1, &colorAttachment);
            glDeleteRenderbuffers(1, &depthAttachment);
        }

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

        // Integer color attachment for storing object IDs
        glGenTextures(1, &colorAttachment);
        glBindTexture(GL_TEXTURE_2D, colorAttachment);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32I, width, height, 0, GL_RED_INTEGER, GL_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorAttachment, 0);

        // Depth attachment
        glGenRenderbuffers(1, &depthAttachment);
        glBindRenderbuffer(GL_RENDERBUFFER, depthAttachment);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthAttachment);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            RE_LOG_ERROR("Object picker framebuffer incomplete!");
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void ObjectPicker::Resize(int w, int h) {
        if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return;
        if (w == width && h == height) return;
        width = w;
        height = h;
        Invalidate();
    }

    void ObjectPicker::RenderObjectIDs(const Scene& scene, const Camera& camera) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, width, height);

        // Clear with -1 (no object)
        int clearValue = -1;
        glClearBufferiv(GL_COLOR, 0, &clearValue);
        glClear(GL_DEPTH_BUFFER_BIT);

        glEnable(GL_DEPTH_TEST);

        pickShader.Bind();
        pickShader.SetMat4("view", camera.GetViewMatrix());
        pickShader.SetMat4("projection", camera.GetProjectionMatrix());

        int objectIndex = 0;
        for (const auto& gameObject : scene.GetGameObjects()) {
            if (!gameObject->IsActive()) {
                objectIndex++;
                continue;
            }
            auto modelComponent = gameObject->GetComponent<ModelComponent>();
            if (!modelComponent) {
                objectIndex++;
                continue;
            }

            glm::mat4 modelMatrix = gameObject->transform.GetWorldMatrix();
            pickShader.SetMat4("model", modelMatrix);
            pickShader.SetInt("objectID", objectIndex);
            modelComponent->Draw();

            objectIndex++;
        }

        pickShader.Unbind();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    int ObjectPicker::Pick(int mouseX, int mouseY) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glReadBuffer(GL_COLOR_ATTACHMENT0);

        // Flip Y (ImGui uses top-left origin, OpenGL uses bottom-left)
        int flippedY = height - mouseY - 1;

        if (mouseX < 0 || mouseX >= width || flippedY < 0 || flippedY >= height) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return -1;
        }

        int objectID = -1;
        glReadPixels(mouseX, flippedY, 1, 1, GL_RED_INTEGER, GL_INT, &objectID);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return objectID;
    }
}
