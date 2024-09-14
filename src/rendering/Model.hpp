#pragma once

#include "core/PrecompiledHeader.hpp"
#include "Mesh.hpp"
#include "Texture.hpp"

class ShaderProgram;
class TerrainTriangle;

class Model {
public:
    // model data 
    std::vector<Texture*> textures_loaded;	// stores all the textures loaded so far, optimization to make sure textures aren't loaded more than once.
    std::vector<Mesh> meshes;
    std::string directory;
    std::string modelPath;
    std::string shaderType;
    bool standardLayout;
    float min[3] = { std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()};
    float max[3] = { -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    
    Model() {
        std::cout << "default" << std::endl;
    }
    ~Model() {
        std::cout << "destructor" << std::endl;
    }
    Model(TerrainTriangle* triangle);
    Model(std::string path, std::string shaderType, bool standardLayout);
    void Draw();
    void loadModel();
    void loadModel(TerrainTriangle* triangle);
    float* getMaxCoordinates();
    float* getMinCoordinates();
    
private:
    void processNode(aiNode *node, const aiScene *scene);
    Mesh processMesh(aiMesh *mesh, const aiScene *scene);
    Mesh createMesh(
        std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, 
        std::vector<Texture*> textures);
    unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma = false);
    std::vector<Texture*> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
    glm::vec3 calculateCentroid(const std::vector<Mesh>& meshes);
    glm::mat3 calculatePrincipalAxes(const std::vector<Mesh>& meshes);
};
