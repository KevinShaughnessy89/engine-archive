#include "InstancedModel.hpp"

#include "core/PrecompiledHeader.hpp"

InstancedModel::InstancedModel() : Model() {
}

InstancedModel::InstancedModel(std::vector<MeshVertex>&& vertices) {
    instancedMeshes.emplace_back(std::move(vertices));
}

InstancedModel::InstancedModel(std::vector<MeshVertex>&& vertices,
                               std::vector<unsigned int>&& indices) {
    instancedMeshes.emplace_back(std::move(vertices), std::move(indices));
}

InstancedModel::InstancedModel(std::vector<MeshVertex>&& vertices,
                               std::vector<unsigned int>&& indices, Texture* texture) {
    std::vector<Texture*> textureVec = {texture};
    instancedMeshes.emplace_back(std::move(vertices), std::move(indices), std::move(textureVec));
}

InstancedModel::InstancedModel(std::vector<MeshVertex>&& vertices,
                               std::vector<unsigned int>&& indices,
                               std::vector<Texture*>&& textures) {
    instancedMeshes.emplace_back(std::move(vertices), std::move(indices), std::move(textures));
}

void InstancedModel::render(ShaderProgram* shader, int firstFreeTextureID) {
    for (auto& mesh : instancedMeshes) {
        mesh.render(shader, firstFreeTextureID);
    }
}

void InstancedModel::updateBufferData(std::vector<InstancedMeshVertex>&& bufferData) {
    for (auto& mesh : instancedMeshes) {
        mesh.instancedBufferData = std::move(bufferData);
    }
}
