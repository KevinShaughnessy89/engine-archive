#ifndef _MODEL
#define _MODEL

#include "IOpenGL.h"
#include "Mesh.h"
#include "ShaderProgram.h"
#include "Texture.h"

using namespace std;

unsigned int TextureFromFile(const char *path, const string &directory, bool gamma = false);

class Model {
public:
    // model data 
    vector<Texture> textures_loaded;	// stores all the textures loaded so far, optimization to make sure textures aren't loaded more than once.
    vector<Mesh> meshes;
    string directory;
    bool gammaCorrection;
    float min[3] = { std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()};
    float max[3] = { -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    
    Model(string const &path, bool gamma = false) : gammaCorrection(gamma);
    Model(std::vector<ModelVertices> modelVertices, std::vector<int> modelIndice, std::vector<Texture*> textures);
    void Draw(ShaderProgram &shader, AssetType assetType);
    float* getMaxCoordinates();
    float* getMinCoordinates();
    
private:
    void loadModel(string const &path);
    void processNode(aiNode *node, const aiScene *scene);
    Mesh processMesh(aiMesh *mesh, const aiScene *scene);
    vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, string typeName);
    glm::vec3 calculateCentroid(const std::vector<Mesh>& meshes);
    glm::mat3 calculatePrincipalAxes(const std::vector<Mesh>& meshes);
};

#endif