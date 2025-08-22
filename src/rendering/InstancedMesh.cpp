#include "InstancedMesh.hpp"

#include "ShaderProgram.hpp"
#include "rendering/Texture.hpp"

InstancedMesh::InstancedMesh(std::vector<MeshVertex>&& vertices) : Mesh(std::move(vertices)) {
}

InstancedMesh::InstancedMesh(std::vector<MeshVertex>&& vertices,
                             std::vector<unsigned int>&& indices)
    : Mesh(std::move(vertices), std::move(indices)) {
}

InstancedMesh::InstancedMesh(std::vector<MeshVertex>&& vertices,
                             std::vector<unsigned int>&& indices, std::vector<Texture*>&& textures)
    : Mesh(std::move(vertices), std::move(indices)) {
    this->textures = textures;
}

InstancedMesh::InstancedMesh(std::vector<MeshVertex>&& vertices,
                             std::vector<unsigned int>&& indices, Texture* texture)
    : Mesh(std::move(vertices), std::move(indices)) {
    textures.push_back(texture);
}

void InstancedMesh::setupMesh() {
    Mesh::setupMesh();

    // Set up instanced attributes
    glGenBuffers(1, &instancedVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instancedVBO);
    glBufferData(GL_ARRAY_BUFFER, maxInstances * sizeof(InstancedMeshVertex), NULL, GL_STREAM_DRAW);

    // position (instanced)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(InstancedMeshVertex),
                          (void*)offsetof(InstancedMeshVertex, position));
    glVertexAttribDivisor(2, 1);

    // size (instanced)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(InstancedMeshVertex),
                          (void*)offsetof(InstancedMeshVertex, size));
    glVertexAttribDivisor(3, 1);

    // color (instanced)
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(InstancedMeshVertex),
                          (void*)offsetof(InstancedMeshVertex, color));
    glVertexAttribDivisor(4, 1);
}

void InstancedMesh::render(ShaderProgram* shader, int firstFreeTextureId,
                           const std::vector<InstancedMeshVertex>& bufferData) {
    if (!meshSetup) {
        setupMesh();
    }

    glBindBuffer(GL_ARRAY_BUFFER, instancedVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, instanceCount * sizeof(InstancedMeshVertex),
                    bufferData.data());

    glDrawElementsInstanced(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0, instanceCount);

    glBindVertexArray(0);
}