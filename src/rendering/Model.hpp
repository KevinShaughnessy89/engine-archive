#pragma once
#include "Mesh.hpp"
#include "Texture.hpp"
#include "core/PrecompiledHeader.hpp"

class TerrainTriangle;
struct GeometricData;
class ShaderProgram;

class Model {
   public:
    // model data
    size_t modelID;
    glm::mat4 modelMatrix;
    glm::mat3 inverseTranspose;
    std::vector<Mesh*> meshes;
    std::string directory;
    std::string modelPath;

    float min[3] = {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(),
                    std::numeric_limits<float>::infinity()};
    float max[3] = {-std::numeric_limits<float>::infinity(),
                    -std::numeric_limits<float>::infinity(),
                    -std::numeric_limits<float>::infinity()};

    Model();

    Model(Model& other);

    Model(std::string path);
    Model(std::vector<MeshVertex> vertices);
    Model(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices);
    Model(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, Texture* texture);
    Model(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices,
          std::vector<Texture*> textures);
    ~Model();
    void render(ShaderProgram* shader, int firstFreeTextureId);
    void useTriangleStrips(bool value);
    void calculatRenderData();
    void loadModel();
    void generateFallbackModel();
    std::vector<MeshVertex> getMeshVertices() {
        std::vector<MeshVertex> results;
        for (auto& mesh : meshes) {
            results.insert(results.end(), mesh->vertices.begin(), mesh->vertices.end());
        }
        return results;
    }
    std::vector<unsigned int> getIndices() {
        std::vector<unsigned int> results;
        for (auto& mesh : meshes) {
            results.insert(results.end(), mesh->indices.begin(), mesh->indices.end());
        }
        return results;
    }
    glm::mat3 calculateInverseTranspose();
    GeometricData calculateGeometricData();
    glm::vec3 getMaxCoordinates();
    glm::vec3 getMinCoordinates();
    static size_t getNextID();
    void setModelMatrix(glm::mat4 modelMatrix) { this->modelMatrix = modelMatrix; }
    void setMesh(Mesh* mesh) { meshes.push_back(std::move(mesh)); }
    glm::mat4 getModelMatrix() { return modelMatrix; }
    glm::mat3 getInverseTranspose() { return inverseTranspose; }

   private:
    void processNode(aiNode* node, const aiScene* scene);
    void processMesh(aiMesh* mesh, const aiScene* scene);
    void createMesh(std::vector<MeshVertex>& vertices, std::vector<unsigned int>& indices,
                    std::vector<Texture*>& textures);
    unsigned int TextureFromFile(const char* path, const std::string& directory,
                                 bool gamma = false);
    std::vector<Texture*> loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                               std::string typeName);
    glm::vec3 calculateCentroid(const std::vector<Mesh*>& meshes);
    glm::mat3 calculatePrincipalAxes(const std::vector<Mesh*>& meshes);
};
