#pragma once
#include "InstancedMesh.hpp"
#include "Model.hpp"
#include "core/PrecompiledHeader.hpp"

class InstancedModel : public Model {
   public:
    InstancedModel();
    InstancedModel(std::string path);
    InstancedModel(std::vector<MeshVertex>&& vertices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   Texture* texture);
    InstancedModel(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices,
                   std::vector<Texture*>&& textures);
    std::vector<InstancedMesh> instancedMeshes;
    void updateBufferData(std::vector<InstancedMeshVertex>&& bufferData);
    void render(ShaderProgram* shader, int firstFreeTextureID);

   private:
    void loadModel();
    void processNode(aiNode* node, const aiScene* scene);
    void processMesh(aiMesh* mesh, const aiScene* scene);
    void createMesh(std::vector<MeshVertex>& vertices, std::vector<unsigned int>& indices,
                    std::vector<Texture*>& textures);
    std::vector<Texture*> loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                               std::string typeName);
};
