#pragma once
#include "core/PrecompiledHeader.hpp"
#include "InstancedMesh.hpp"
#include "Model.hpp"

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

    void render(ShaderProgram* shader, int firstFreeTextureID,
                std::vector<InstancedMeshVertex> bufferData);
};
