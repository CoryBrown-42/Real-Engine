#pragma once

#include <glad/gl.h>

namespace RealEngine {

    struct FramebufferSpec {
        int width = 1280;
        int height = 720;
        bool hasDepth = true;
        int samples = 1; // 1 = no MSAA
    };

    class Framebuffer {
    public:
        Framebuffer(const FramebufferSpec& spec);
        ~Framebuffer();

        void Bind() const;
        void Unbind() const;
        void Resize(int width, int height);

        unsigned int GetColorAttachment() const { return colorAttachment; }
        unsigned int GetDepthAttachment() const { return depthAttachment; }
        unsigned int GetFBO() const { return fbo; }

        int GetWidth() const { return spec.width; }
        int GetHeight() const { return spec.height; }

        const FramebufferSpec& GetSpec() const { return spec; }

    private:
        void Invalidate();

        unsigned int fbo = 0;
        unsigned int colorAttachment = 0;
        unsigned int depthAttachment = 0;
        FramebufferSpec spec;
    };
}
