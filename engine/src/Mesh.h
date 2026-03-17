#pragma once

#include <vector>
#include <string>
#include <glm/glm.hpp>

namespace RealEngine {
    struct Vertex {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
    };

    struct MeshTexture {
        unsigned int id;
        std::string type;
    };

    class Mesh {
    public:
        // mesh data
        std::vector<Vertex>       vertices;
        std::vector<unsigned int> indices;
        std::vector<MeshTexture>  textures;

        Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<MeshTexture> textures);
        void Draw();
    private:
        //  render data
        unsigned int VAO, VBO, EBO;

        void setupMesh();
    };
}
