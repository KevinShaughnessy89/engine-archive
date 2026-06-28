#pragma once
#include "InstancedMesh.hpp"
#include "Model.hpp"
#include "core/PrecompiledHeader.hpp"

class InstancedModel : public Model {
   public:
    InstancedModel();
    InstancedModel(std::string path) {}
    InstancedModel(std::vector<MeshVertex>&& vertices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   Texture* texture);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   std::vector<Texture*>&& textures);
    std::vector<InstancedMesh> instancedMeshes;
    void updateBufferData(std::vector<InstancedMeshVertex>&& bufferData);
    void render(ShaderProgram* shader, int firstFreeTextureID);
};
