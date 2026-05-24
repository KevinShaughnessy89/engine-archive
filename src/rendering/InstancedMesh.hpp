#pragma once
#include "core/PrecompiledHeader.hpp"

#include <vector>

#include "Mesh.hpp"

class Texture;
class ShaderProgram;

struct InstancedMeshVertex {
    glm::vec3 position;
    glm::vec3 size;
    glm::vec3 color;
    glm::vec2 skew;  // x/y skew factor
    float rotation;  // rotation around camera forward
};

class InstancedMesh : public Mesh {
   public:
    InstancedMesh(std::vector<MeshVertex>&& vertices);

    // Construct with move semantics
    InstancedMesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices);

    InstancedMesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                  std::vector<Texture*>&& textures);

    InstancedMesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                  Texture* texture);

    void setupMesh();
    void render(ShaderProgram* shader, int firstFreeTextureId = 0,
                const std::vector<InstancedMeshVertex>& bufferData = {});

    GLuint instancedVBO = 0;
    GLuint instancedVAO = 0;
    int maxInstances = 100000;

   private:
    std::vector<MeshVertex> instancedVertices;
    std::vector<InstancedMeshVertex> instancedBufferData;
};
