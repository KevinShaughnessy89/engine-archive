#pragma once
#include "ModelType.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/ShaderType.hpp"

class Model;
class InstancedModel;
class Texture;

class ModelLoader {
   public:
    ModelLoader() = default;

    void create(const std::string& name, const std::string& path, ShaderType shaderType,
                RenderLayer renderLayer, ModelType type,
                std::vector<std::pair<std::string, std::string>> uniforms);
    void loadScene(const std::string& path);

    std::vector<std::unique_ptr<Model>> models;
    std::vector<std::unique_ptr<InstancedModel>> instancedModels;
    std::unordered_map<std::string, std::vector<entt::entity>> entities;

   private:
    Assimp::Importer importer;

    std::vector<std::pair<std::string, std::string>> parseUniforms(const rapidjson::Value& value);

    void loadModel(Model* model);
    void processNode(Model* model, aiNode* node, const aiScene* scene, ModelType type);
    void processMesh(Model* model, aiMesh* mesh, const aiScene* scene, ModelType type);
    void createMesh(Model* model, std::vector<MeshVertex>& vertices,
                    std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                    ModelType type);
    std::vector<Texture*> loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                               std::string typeName);
};
