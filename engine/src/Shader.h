#pragma once

#include <string>
#include <unordered_map>
#include <glm/glm.hpp>

namespace RealEngine {

    class Shader {
    public:
        Shader() : programID(0) {}
        Shader(const std::string& vertexSource, const std::string& fragmentSource);
        ~Shader();

        void Bind() const;
        void Unbind() const;

        unsigned int GetID() const { return programID; }

        // Uniform setters
        void SetInt(const std::string& name, int value) const;
        void SetFloat(const std::string& name, float value) const;
        void SetVec2(const std::string& name, const glm::vec2& value) const;
        void SetVec3(const std::string& name, const glm::vec3& value) const;
        void SetVec4(const std::string& name, const glm::vec4& value) const;
        void SetMat3(const std::string& name, const glm::mat3& value) const;
        void SetMat4(const std::string& name, const glm::mat4& value) const;
        void SetBool(const std::string& name, bool value) const;

        static Shader LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);

    private:
        unsigned int programID;
        mutable std::unordered_map<std::string, int> uniformLocationCache;

        int GetUniformLocation(const std::string& name) const;
        static unsigned int CompileShader(unsigned int type, const std::string& source);
        static std::string ReadFile(const std::string& path);
    };
}
