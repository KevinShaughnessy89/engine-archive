#pragma once

#include <vector>

#include "Mesh.hpp"

class Texture;
class ShaderProgram;

struct InstancedMeshVertex {
    glm::vec3 position;
    glm::vec3 size;
    glm::vec3 color;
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
    int instanceCount = 0;
    int maxInstances = 1000;

   private:
    std::vector<MeshVertex> instancedVertices;
    std::vector<InstancedMeshVertex> instancedBufferData;
};
