#pragma once

#include "core/PrecompiledHeader.hpp"
#include "Mesh.hpp"
#include "Texture.hpp"

class ShaderProgram;
class TerrainTriangle;
struct GeometricData;

class Model {
public:
    // model data
    size_t modelID;
    glm::mat4 modelMatrix;
    glm::mat3 inverseTranspose;
    std::vector<Mesh> meshes;
    std::string directory;
    std::string modelPath;
    std::string shaderType;
    
    float min[3] = { std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()};
    float max[3] = { -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    
    Model();
    Model(std::string path, std::string shaderType);
    Model(std::vector<MeshVertex> vertices, const std::string& shaderType);
    Model(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices,
         Texture* texture, const std::string& shaderType); 
    ~Model() {}
    void render();
    void useTriangleStrips(bool value);
    void calculatRenderData();
    void loadModel();
    glm::mat3 calculateInverseTranspose();
    GeometricData calculateGeometricData();
    glm::vec3 getMaxCoordinates();
    glm::vec3 getMinCoordinates();
    static size_t getNextID();
    void setModelMatrix(glm::mat4 modelMatrix) {this->modelMatrix = modelMatrix; }
    void setMesh(Mesh* mesh) {meshes.push_back(std::move(*mesh)); }
    glm::mat4 getModelMatrix() { return modelMatrix; }
    glm::mat3 getInverseTranspose() { return inverseTranspose; }

private:
    void processNode(aiNode *node, const aiScene *scene);
    void processMesh(aiMesh *mesh, const aiScene *scene);
    void createMesh(
        std::vector<MeshVertex>& vertices, std::vector<unsigned int>& indices, 
        std::vector<Texture*>& textures);
    unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma = false);
    std::vector<Texture*> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
    glm::vec3 calculateCentroid(const std::vector<Mesh>& meshes);
    glm::mat3 calculatePrincipalAxes(const std::vector<Mesh>& meshes);
};
