#pragma once
#include <iterator>

#include "ModelType.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/ShaderType.hpp"

class Model;
struct Renderable;
struct InstancedRenderable;
class InstancedModel;
class Texture;

struct MaterialTextureEntry {
    std::string texture;
    std::string uniform;
};

struct MaterialTextureOverride {
    std::string material;
    std::vector<MaterialTextureEntry> textures;
};

class ModelLoader {
   public:
    ModelLoader();
    ~ModelLoader();

    void create(const std::string& name, const std::string& path, ShaderType shaderType,
                RenderLayer renderLayer, ModelType type,
                std::vector<std::pair<std::string, std::string>> uniforms,
                std::unordered_map<std::string, MaterialTextureOverride> materialData);
    void loadScene(const std::string& path);
    Model* getModel(const std::string& name, int index = 0);
    InstancedModel* getInstancedModel(const std::string& name, int index = 0);
    Renderable& getRenderable(const std::string& name, int index = 0);
    InstancedRenderable& getInstancedRenderable(const std::string& name, int index = 0);
    entt::entity getEntity(const std::string& name, int index = 0);
    void PrintScene(const aiScene* scene, bool detailed = true);
    void PrintNode(const aiNode* node, int depth = 0, bool detailed = true);
    void PrintMeshSummary(const aiScene* scene, bool detailed = true);
    void PrintMaterialSummary(const aiScene* scene);
    void PrintSceneMetadata(const aiScene* scene);
    void PrintMetadataEntry(const aiMetadata* metadata, unsigned i);

    std::vector<std::unique_ptr<Model>> models;
    std::vector<std::unique_ptr<InstancedModel>> instancedModels;
    std::unordered_map<std::string, std::vector<entt::entity>> entities;

   private:
    Assimp::Importer importer;

    std::vector<std::pair<std::string, std::string>> parseUniforms(const rapidjson::Value& value);

    void loadModel(Model* model);
    template <typename ModelT>
    void processNode(ModelT* model, aiNode* node, const aiScene* scene,
                     const std::unordered_map<std::string, MaterialTextureOverride>& materialData);
    template <typename ModelT>
    void processMesh(ModelT* model, aiMesh* mesh, const aiScene* scene, const glm::mat4& transform,
                     const glm::mat3& normalMatrix,
                     const std::unordered_map<std::string, MaterialTextureOverride>& materialData);
    void createMesh(Model* model, std::vector<MeshVertex>& vertices,
                    std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                    std::string material);
    void createMesh(InstancedModel* model, std::vector<MeshVertex>& vertices,
                    std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                    std::string material);
    std::vector<Texture*> loadMaterialTextures(aiMaterial* mat, aiTextureType type);
};
