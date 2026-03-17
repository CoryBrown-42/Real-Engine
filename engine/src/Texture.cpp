#include "Texture.h"
#include "Log.h"

#include <glad/gl.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace RealEngine {

    Texture::Texture() : textureID(0), width(0), height(0), channels(0), loaded(false) {}

    Texture::Texture(const std::string& path) : filePath(path), loaded(false) {
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
        
        if (data) {
            GLenum internalFormat = GL_RGB;
            GLenum dataFormat = GL_RGB;
            if (channels == 4) {
                internalFormat = GL_RGBA8;
                dataFormat = GL_RGBA;
            } else if (channels == 3) {
                internalFormat = GL_RGB8;
                dataFormat = GL_RGB;
            } else if (channels == 1) {
                internalFormat = GL_R8;
                dataFormat = GL_RED;
            }

            glGenTextures(1, &textureID);
            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, dataFormat, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            stbi_image_free(data);
            loaded = true;
            RE_LOG_INFO("Loaded texture: " + path);
        } else {
            RE_LOG_ERROR("Failed to load texture: " + path);
            *this = CreateWhite();
        }
    }

    Texture::~Texture() {
        // Note: in a real engine we'd use ref counting or RAII wrapper
        // For now textures are managed by ResourceManager
    }

    void Texture::Bind(unsigned int slot) const {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, textureID);
    }

    void Texture::Unbind() const {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    Texture Texture::CreateFromData(unsigned char* data, int width, int height, int channels) {
        Texture tex;
        tex.width = width;
        tex.height = height;
        tex.channels = channels;

        GLenum format = GL_RGB;
        if (channels == 4) format = GL_RGBA;
        else if (channels == 1) format = GL_RED;

        glGenTextures(1, &tex.textureID);
        glBindTexture(GL_TEXTURE_2D, tex.textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        tex.loaded = true;
        return tex;
    }

    Texture Texture::CreateWhite() {
        Texture tex;
        tex.width = 1;
        tex.height = 1;
        tex.channels = 4;
        unsigned char white[] = { 255, 255, 255, 255 };

        glGenTextures(1, &tex.textureID);
        glBindTexture(GL_TEXTURE_2D, tex.textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        tex.loaded = true;
        return tex;
    }
}
