#include "InstancedModel.hpp"

#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/TextureManager.hpp"

InstancedModel::InstancedModel() {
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

glm::vec3 InstancedModel::getMaxCoordinates() {
    return glm::vec3(max[0], max[1], max[2]);
}

glm::vec3 InstancedModel::getMinCoordinates() {
    return glm::vec3(min[0], min[1], min[2]);
}

void InstancedModel::updateBufferData(std::vector<InstancedMeshVertex>&& bufferData) {
    for (size_t i = 0; i < instancedMeshes.size(); i++) {
        if (i + 1 == instancedMeshes.size()) {
            instancedMeshes[i].instancedBufferData = std::move(bufferData);
        } else {
            instancedMeshes[i].instancedBufferData = bufferData;
        }
    }
}

void InstancedModel::setInstances(std::vector<InstancedMeshVertex>&& instances) {
    allInstances = std::move(instances);
}

void InstancedModel::updateVisibleInstances(
    const std::vector<InstancedMeshVertex>& visibleInstances) {
    for (auto& mesh : instancedMeshes) {
        mesh.instancedBufferData = visibleInstances;
    }
}

void InstancedModel::addTexture(std::string name, std::string uniform) {
    Texture* texture = Textures.getTexture(name);
    texture->setUniform(uniform);
    for (auto& mesh : instancedMeshes) {
        mesh.textures.push_back(texture);
    }
}

