#pragma once

#include <string>

namespace RealEngine {

    class Texture {
    public:
        Texture();
        Texture(const std::string& path);
        ~Texture();

        void Bind(unsigned int slot = 0) const;
        void Unbind() const;

        unsigned int GetID() const { return textureID; }
        int GetWidth() const { return width; }
        int GetHeight() const { return height; }
        const std::string& GetPath() const { return filePath; }
        bool IsLoaded() const { return loaded; }

        // Create from raw data
        static Texture CreateFromData(unsigned char* data, int width, int height, int channels);
        // Create a 1x1 white texture (default)
        static Texture CreateWhite();

    private:
        unsigned int textureID = 0;
        int width = 0;
        int height = 0;
        int channels = 0;
        std::string filePath;
        bool loaded = false;
    };
}
