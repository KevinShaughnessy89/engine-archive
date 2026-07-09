#pragma once
#include "InstancedMesh.hpp"
#include "Model.hpp"
#include "core/PrecompiledHeader.hpp"

class InstancedModel : public Model {
   public:
    InstancedModel();
    InstancedModel(std::vector<MeshVertex>&& vertices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   Texture* texture);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   std::vector<Texture*>&& textures);
    std::vector<InstancedMesh> instancedMeshes;
    void updateBufferData(std::vector<InstancedMeshVertex>&& bufferData);
    void render(ShaderProgram* shader, int firstFreeTextureID);

    // Full, unculled set of instance placements (e.g. every tree in the world). BatchRenderer
    // frustum-culls this each frame and pushes only the visible subset into instancedMeshes via
    // updateVisibleInstances(), rather than submitting every instance to the GPU every frame.
    std::vector<InstancedMeshVertex> allInstances;
    void setInstances(std::vector<InstancedMeshVertex>&& instances);
    void updateVisibleInstances(const std::vector<InstancedMeshVertex>& visibleInstances);
    void addTexture(std::string name, std::string uniform);
};
