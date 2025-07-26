#pragma once

#include "core/PrecompiledHeader.hpp"
#include "Mesh.hpp"
#include "Texture.hpp"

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
    
    float min[3] = { std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()};
    float max[3] = { -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    
    Model();
    Model(Model& other) {
        std::cout << "Model copy constructor called" << std::endl;
    }
    Model(std::string path);
    Model(std::vector<float>&& vertices, std::vector<unsigned int>&& indices,
        std::vector<float>&& texCoords, std::vector<float>&& normals,
        std::vector<float>&& tangents, std::vector<float>&& bitangents,
        Texture* texture);

    Model(std::vector<float>&& vertices, std::vector<unsigned int>&& indices,
        std::vector<float>&& texCoords, std::vector<float>&& normals,
        std::vector<float>&& tangents, std::vector<float>&& bitangents,
        std::vector<Texture*> textures);

    ~Model();
    void render(ShaderProgram* shader, int firstFreeTextureId);
    void useTriangleStrips(bool value);
    void addTexture(Texture* texture) { for (const auto& mesh : meshes) {
        mesh->textures.push_back(texture); 
    }}
    void calculatRenderData();
    void loadModel();
    glm::mat3 calculateInverseTranspose();
    GeometricData calculateGeometricData();
    glm::vec3 getMaxCoordinates();
    glm::vec3 getMinCoordinates();
    static size_t getNextID();
    void setModelMatrix(glm::mat4 modelMatrix) {this->modelMatrix = modelMatrix; }
    void setMesh(Mesh* mesh) {meshes.push_back(std::move(mesh)); }
    glm::mat4 getModelMatrix() { return modelMatrix; }
    glm::mat3 getInverseTranspose() { return inverseTranspose; }

private:
    void processNode(aiNode *node, const aiScene *scene);
    void processMesh(aiMesh *mesh, const aiScene *scene);
 void createMesh(
    std::vector<float>&& vertices,
    std::vector<unsigned int>&& indices,
    std::vector<float>&& texCoords,
    std::vector<float>&& normals,
    std::vector<float>&& tangents,
    std::vector<float>&& bitangents,
    std::vector<Texture*> textures);

    unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma = false);
    std::vector<Texture*> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
    glm::vec3 calculateCentroid(const std::vector<Mesh*>& meshes);
    glm::mat3 calculatePrincipalAxes(const std::vector<Mesh*>& meshes);
};
