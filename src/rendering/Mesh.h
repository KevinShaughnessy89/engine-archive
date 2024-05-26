#ifndef _MESH
#define _MESH

#include "IOpenGL.h"
#include "ShaderProgram.h"
#include <vector>

#define MAX_BONE_INFLUENCE 4

struct Vertex {
    glm::vec4 position;
    glm::vec3 normal;
    glm::vec2 texCoords;
    glm::vec3 tangent;
    // bitangent
    glm::vec3 biTangent;
    //bone indexes which will influence this vertex
    int m_BoneIDs[MAX_BONE_INFLUENCE];
    //weights from each bone
    float m_Weights[MAX_BONE_INFLUENCE];
};

struct Texture {
    unsigned int id;
    std::string type;
    std::string path;
};

class Mesh {
    public:
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures);

        void Draw(ShaderProgram &shader);
    
    private:
        unsigned int VBO, VAO, EBO;
        void setupMesh();
};

#endif 