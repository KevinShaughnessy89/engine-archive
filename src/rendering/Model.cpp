#include "Model.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/TextureManager.hpp"
#include "collision/shapes/GeometricData.hpp"
#include "rendering/ShaderProgram.hpp"

Model::Model() : modelPath(std::string("")),
                 modelMatrix(glm::mat4(1.0f)), inverseTranspose(glm::mat3(1.0f)),
                 modelID(Model::getNextID()) {}

Model::Model(std::string modelPath)
    :   modelPath(modelPath),
        modelMatrix(glm::mat4(1.0f)), inverseTranspose(glm::mat3(1.0f)),
        modelID(Model::getNextID())
{
    loadModel();
    calculateGeometricData();
}

Model::Model(std::vector<float>&& vertices, std::vector<unsigned int>&& indices,
             std::vector<float>&& texCoords, std::vector<float>&& normals,
             std::vector<float>&& tangents, std::vector<float>&& bitangents,
             std::vector<Texture*> textures)
    : Model() {
    createMesh(
        std::move(vertices),
        std::move(indices),
        std::move(texCoords),
        std::move(normals),
        std::move(tangents),
        std::move(bitangents),
        textures
    );
}

Model::Model(std::vector<float>&& vertices, std::vector<unsigned int>&& indices,
             std::vector<float>&& texCoords, std::vector<float>&& normals,
             std::vector<float>&& tangents, std::vector<float>&& bitangents,
             Texture* texture)
    : modelPath(""),
      modelMatrix(glm::mat4(1.0f)),
      inverseTranspose(glm::mat3(1.0f)),
      modelID(Model::getNextID())
{
    if (texture == nullptr) {
        std::cout << "Warning: Texture is null for model creation." << std::endl;
        return;
    }

    std::vector<Texture*> textures;
    textures.push_back(texture);

    createMesh(
        std::move(vertices),
        std::move(indices),
        std::move(texCoords),
        std::move(normals),
        std::move(tangents),
        std::move(bitangents),
        textures
    );
}


// Destructor to clean up mesh pointers
Model::~Model() {
    std::cout << "~~~~~~ MODEL DESTRUCTOR CALLED ~~~~~~" << std::endl;
    for (Mesh* mesh : meshes) {
        delete mesh;
    }
    meshes.clear();
}

// Removed because this is handled in BatchRenderer::renderBatches()
// void Model::calculatRenderData() {
//     calculateInverseTranspose();
// }

void Model::render(ShaderProgram* shader, int firstFreeTextureId) 
{
    // calculatRenderData();
    for (auto* mesh : meshes) {
        mesh->render(shader, firstFreeTextureId); 
    }
}

glm::vec3 Model::getMaxCoordinates() { 
    float* temp = new float[3];
    temp[0] = max[0];
    temp[1] = max[1];
    temp[2] = max[2];

    return glm::vec3(temp[0], temp[1], temp[2]);
}

glm::vec3 Model::getMinCoordinates() {
    float* temp = new float[3];
    temp[0] = min[0];
    temp[1] = min[1];
    temp[2] = min[2];

    return glm::vec3(temp[0], temp[1], temp[2]);
}

void Model::loadModel() {
    // read file via ASSIMP
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(modelPath.c_str(), aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
    // check for errors
    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) // if is Not Zero
    {
        std::cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
        return;
    }
    // retrieve the directory path of the filepath
    this->directory = modelPath.substr(0, modelPath.find_last_of('/'));

    // process ASSIMP's root node recursively
    processNode(scene->mRootNode, scene);

}

    // processes a node in a recu   rsive fashion. Processes each individual mesh located at the node and repeats this process on its children nodes (if any).
void Model::processNode(aiNode *node, const aiScene *scene) {
    // process each mesh located at the current node
    for(unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        // the node object only contains indices to index the actual objects in the scene. 
        // the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        processMesh(mesh, scene);
    }
    // after we've processed all of the meshes (if any) we then recursively process each of the children nodes
    for(unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }

}

void Model::processMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> texCoords;
    std::vector<float> tangents;
    std::vector<float> bitangents;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;

    positions.reserve(mesh->mNumVertices * 4);   // vec4
    if (mesh->HasNormals()) normals.reserve(mesh->mNumVertices * 3);
    if (mesh->mTextureCoords[0]) {
        texCoords.reserve(mesh->mNumVertices * 2);
        tangents.reserve(mesh->mNumVertices * 3);
        bitangents.reserve(mesh->mNumVertices * 3);
    }

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        float x = mesh->mVertices[i].x;
        float y = mesh->mVertices[i].y;
        float z = mesh->mVertices[i].z;
        float w = 1.0f;

        // Position
        positions.emplace_back(x);
        positions.emplace_back(y);
        positions.emplace_back(z);
        positions.emplace_back(w);

        // OBB Min/Max
        if (min[0] == std::numeric_limits<float>::infinity()) {
            min[0] = max[0] = x;
            min[1] = max[1] = y;
            min[2] = max[2] = z;
        } else {
            min[0] = std::min(min[0], x); max[0] = std::max(max[0], x);
            min[1] = std::min(min[1], y); max[1] = std::max(max[1], y);
            min[2] = std::min(min[2], z); max[2] = std::max(max[2], z);
        }

        // Normal
        if (mesh->HasNormals()) {
            normals.emplace_back(mesh->mNormals[i].x);
            normals.emplace_back(mesh->mNormals[i].y);
            normals.emplace_back(mesh->mNormals[i].z);
        }

        // UVs, Tangents, Bitangents
        if (mesh->mTextureCoords[0]) {
            texCoords.emplace_back(mesh->mTextureCoords[0][i].x);
            texCoords.emplace_back(mesh->mTextureCoords[0][i].y);

            tangents.emplace_back(mesh->mTangents[i].x);
            tangents.emplace_back(mesh->mTangents[i].y);
            tangents.emplace_back(mesh->mTangents[i].z);

            bitangents.emplace_back(mesh->mBitangents[i].x);
            bitangents.emplace_back(mesh->mBitangents[i].y);
            bitangents.emplace_back(mesh->mBitangents[i].z);
        }
    }

    // Indices
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }

    // Materials (unchanged)
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
    std::vector<Texture*> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

    std::vector<Texture*> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

    std::vector<Texture*> normalMaps = loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

    std::vector<Texture*> heightMaps = loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());

    // Mesh creation (you must update this function to accept new vectors)
    createMesh(
        std::move(positions),
        std::move(indices),
        std::move(texCoords),
        std::move(normals),
        std::move(tangents),
        std::move(bitangents),
        textures
    );
}

void Model::createMesh(
    std::vector<float>&& vertices,
    std::vector<unsigned int>&& indices,
    std::vector<float>&& texCoords,
    std::vector<float>&& normals,
    std::vector<float>&& tangents,
    std::vector<float>&& bitangents,
    std::vector<Texture*> textures) {

            if (std::any_of(textures.begin(), textures.end(), [](Texture* t) {
                return t == nullptr;
            })) {
                std::cout << "Warning: texture is null or textures vector is empty." << std::endl;
                return;
            }
            
            Mesh* newMesh = new Mesh(
                std::move(vertices),
                std::move(indices),
                std::move(texCoords),
                std::move(normals),
                std::move(tangents),
                std::move(bitangents),
                textures
            );
            
            this->meshes.push_back(newMesh);
}

    // checks all material textures of a given type and loads the textures if they're not loaded yet.
    // the required info is returned as a Texture struct.
std::vector<Texture*> Model::loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
    std::vector<Texture*> textures;
    for(unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);
        Texture* texture = Textures.getTexture(str.C_Str());
        textures.push_back(texture);
    }
    return textures;
}

glm::vec3 Model::calculateCentroid(const std::vector<Mesh*>& meshes) {
    // if (meshes.empty()) {
    //     return glm::vec3(1.0f);
    // }

    // // get rows for MatrixXd
    // int rowCount = 0;
    // for (size_t i = 0; i < meshes.size(); i++) {
    //         rowCount += meshes[i]->vertices.size();
    // }

    // // Convert vertices to Eigen format
    // Eigen::MatrixXd points(rowCount, 3);
    // int matrixCount = 0;
    // for (size_t i = 0; i < meshes.size(); i++) {
    //     for (size_t j = 0; j < meshes[i]->vertices.size(); ++j) {
    //         points.row(matrixCount++) << meshes[i]->vertices[j].position.x, meshes[i]->vertices[j].position.y, meshes[i]->vertices[j].position.z;
    //     }
    // }

    // // Calculate centroid
    // Eigen::Vector3d centroid = points.colwise().mean();

    // return glm::vec3(
    //         static_cast<float>(centroid.x()),
    //         static_cast<float>(centroid.y()),
    //         static_cast<float>(centroid.z()));
            
}

// glm::mat3 Model::calculatePrincipalAxes(const std::vector<Mesh*>& meshes) {
//     if (meshes.empty()) {
//         return glm::mat3(1.0f);
//     }

//     // get rows for MatrixXd
//     int rowCount = 0;
//     for (size_t i = 0; i < meshes.size(); i++) {
//             rowCount += meshes[i]->vertices.size();
//     }

//     // Convert vertices to Eigen format
//     Eigen::MatrixXd points(rowCount, 3);
//     int matrixCount = 0;
//     for (size_t i = 0; i < meshes.size(); i++) {
//         for (size_t j = 0; j < meshes[i]->vertices.size(); ++j) {
//             points.row(matrixCount++) << meshes[i]->vertices[j].position.x, meshes[i]->vertices[j].position.y, meshes[i]->vertices[j].position.z;
//         }
//     }

//     // Calculate centroid
//     Eigen::Vector3d centroid = points.colwise().mean();

//     // Center the points
//     points.rowwise() -= centroid.transpose();

//     // Compute covariance matrix
//     Eigen::Matrix3d covariance = (points.transpose() * points) / double(points.rows() - 1);

//     // Perform eigendecomposition
//     Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigensolver(covariance);

//     // Return eigenvectors (columns are the principal axes)
//     Eigen::Matrix3d principleAxes = eigensolver.eigenvectors().rowwise().reverse();

//     glm::mat3 output;
    
//     for (int i = 0; i < 3; ++i) {
//         for (int j = 0; j < 3; ++j) {
//             // Note: Eigen is column-major by default, same as GLM
//             output[j][i] = static_cast<float>(principleAxes(i, j));
//         }
//     }

//     return output;
// }

size_t Model::getNextID() {
    static int id = 1;
    return id++;
}

glm::mat3 Model::calculateInverseTranspose() {
    glm::mat3 mat3Model = glm::mat3(modelMatrix);

    float determinant = glm::determinant(mat3Model);

    if (std::abs(determinant) < 1e-6) {
        std::cerr << "Error: Determinant is zero, matrix is not invertible! (calculateInverseTranspose() on object " << std::endl;
        glm::mat3 identityMatrix = glm::mat3(1.0f);
        return identityMatrix;
    }

    glm::mat3 inverseMat = glm::inverse(mat3Model);
    glm::mat3 inverseTranspose = glm::transpose(inverseMat);

    return inverseTranspose;
}

GeometricData Model::calculateGeometricData() {
    GeometricData geoData;
    // geoData.min = getMinCoordinates();
    // geoData.max = getMaxCoordinates();
    // if (meshes.size() > 1) {
    //     for (int i = 0; i < meshes.size(); ++i) {
    //         const auto* mesh = meshes[i];
    //         for (const auto& vertex : mesh->vertices) {
    //             geoData.pointCloud.push_back(quickhull::Vector3(vertex.position.x, vertex.position.y, vertex.position.z));
    //         }
    //     }
    // }
    return geoData;
}

void Model::useTriangleStrips(bool value) {
    for (Mesh* mesh : meshes) {
        mesh->setUseTriangleStrips(value);
    }
}