#include "core/PrecompiledHeader.hpp"
#include "Model.hpp"

#include "collision/shapes/GeometricData.hpp"
#include "core/Core.hpp"
#include "environment/TerrainTriangle.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/TextureManager.hpp"

Model::Model()
    : modelPath(std::string("")),
      modelMatrix(glm::mat4(1.0f)),
      inverseTranspose(glm::mat3(1.0f)),
      modelID(Model::getNextID()) {
}

Model::Model(std::string modelPath)
    : modelPath(modelPath),
      modelMatrix(glm::mat4(1.0f)),
      inverseTranspose(glm::mat3(1.0f)),
      modelID(Model::getNextID()) {
    loadModel();
    calculateGeometricData();
}

Model::Model(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices,
             std::vector<Texture*> textures)
    : Model() {
    createMesh(vertices, indices, textures);
}

Model::Model(std::vector<MeshVertex> vertices) : Model() {
    meshes.push_back(new Mesh(std::move(vertices)));
    calculateGeometricData();
}

Model::Model(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices) : Model() {
    meshes.push_back(new Mesh(std::move(vertices), std::move(indices)));
}

Model::Model(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, Texture* texture)
    : modelPath(""),
      modelMatrix(glm::mat4(1.0f)),
      inverseTranspose(glm::mat3(1.0f)),
      modelID(Model::getNextID()) {
    if (texture == nullptr) {
        std::cout << "Warning: Texture is null for model creation." << std::endl;
        return;
    }

    std::vector<Texture*> textures{texture};
    createMesh(vertices, indices, textures);
    calculateGeometricData();
}

Model::Model(Model& other) {
    this->modelPath = other.modelPath;
    this->modelMatrix = other.modelMatrix;
    this->inverseTranspose = other.inverseTranspose;
    this->modelID = Model::getNextID();
    for (Mesh* mesh : other.meshes) {
        this->meshes.push_back(new Mesh(*mesh));
    }
    this->min[0] = other.min[0];
    this->min[1] = other.min[1];
    this->min[2] = other.min[2];
    this->max[0] = other.max[0];
    this->max[1] = other.max[1];
    this->max[2] = other.max[2];
    calculateGeometricData();
}

// Destructor to clean up mesh pointers
Model::~Model() {
    std::cout << "~~~~~~ MODEL DESTRUCTOR CALLED ~~~~~~" << std::endl;
    for (Mesh* mesh : meshes) {
        delete mesh;
    }
    meshes.clear();
}

void Model::render(ShaderProgram* shader, int firstFreeTextureId) {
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
    const aiScene* scene =
        importer.ReadFile(modelPath.c_str(), aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                                 aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
    // check for errors
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)  // if is Not Zero
    {
        std::cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
        std::cout << "Using fallback model..." << std::endl;
        generateFallbackModel();
        return;
    }
    // retrieve the directory path of the filepath
    this->directory = modelPath.substr(0, modelPath.find_last_of('/'));

    // process ASSIMP's root node recursively
    processNode(scene->mRootNode, scene);
}

// processes a node in a recu   rsive fashion. Processes each individual mesh located at the node
// and repeats this process on its children nodes (if any).
void Model::processNode(aiNode* node, const aiScene* scene) {
    // process each mesh located at the current node
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        // the node object only contains indices to index the actual objects in the scene.
        // the scene contains all the data, node is just to keep stuff organized (like relations
        // between nodes).
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        processMesh(mesh, scene);
    }
    // after we've processed all of the meshes (if any) we then recursively process each of the
    // children nodes
    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        processNode(node->mChildren[i], scene);
    }
}

void Model::processMesh(aiMesh* mesh, const aiScene* scene) {
    // data to fill
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;

    // walk through each of the mesh's vertices
    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        MeshVertex vertex;
        glm::vec3 vector;  // we declare a placeholder vector since assimp uses its own vector class
                           // that doesn't directly convert to glm's vec3 class so we transfer the
                           // data to this placeholder glm::vec3 first.
        // positions
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;

        // Get OBB values (min/max on each axis)
        if (min[0] == std::numeric_limits<float>::infinity()) {
            min[0] = max[0] = vector.x;
            min[1] = max[1] = vector.y;
            min[2] = max[2] = vector.z;
        } else {
            // Update min/max for subsequent vertices
            min[0] = std::min(min[0], vector.x);
            max[0] = std::max(max[0], vector.x);
            min[1] = std::min(min[1], vector.y);
            max[1] = std::max(max[1], vector.y);
            min[2] = std::min(min[2], vector.z);
            max[2] = std::max(max[2], vector.z);
        }

        vertex.position = glm::vec4(vector, 1.0);
        // normals
        if (mesh->HasNormals()) {
            vector.x = mesh->mNormals[i].x;
            vector.y = mesh->mNormals[i].y;
            vector.z = mesh->mNormals[i].z;
            vertex.normal = vector;
        }
        // texture coordinates
        if (mesh->mTextureCoords[0])  // does the mesh contain texture coordinates?
        {
            glm::vec2 vec;
            // a vertex can contain up to 8 different texture coordinates. We thus make the
            // assumption that we won't use models where a vertex can have multiple texture
            // coordinates so we always take the first set (0).
            vec.x = mesh->mTextureCoords[0][i].x;
            vec.y = mesh->mTextureCoords[0][i].y;
            vertex.texCoords = vec;
            // tangent
            vector.x = mesh->mTangents[i].x;
            vector.y = mesh->mTangents[i].y;
            vector.z = mesh->mTangents[i].z;
            vertex.tangent = vector;
            // bitangent
            vector.x = mesh->mBitangents[i].x;
            vector.y = mesh->mBitangents[i].y;
            vector.z = mesh->mBitangents[i].z;
            vertex.bitangent = vector;
        } else
            vertex.texCoords = glm::vec2(0.0f, 0.0f);

        vertices.push_back(vertex);
    }
    // now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the
    // corresponding vertex indices.
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        // retrieve all indices of the face and store them in the indices vector
        for (unsigned int j = 0; j < face.mNumIndices; j++) indices.push_back(face.mIndices[j]);
    }
    // process materials
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
    // we assume a convention for sampler names in the shaders. Each diffuse texture should be named
    // as 'texture_diffuseN' where N is a sequential number ranging from 1 to MAX_SAMPLER_NUMBER.
    // Same applies to other texture as the following list summarizes:
    // diffuse: texture_diffuseN
    // specular: texture_specularN
    // normal: texture_normalN

    // 1. diffuse maps
    std::vector<Texture*> diffuseMaps =
        loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
    // 2. specular maps
    std::vector<Texture*> specularMaps =
        loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    // 3. normal maps
    std::vector<Texture*> normalMaps =
        loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
    // 4. height maps
    std::vector<Texture*> heightMaps =
        loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());

    // return a mesh object created from the extracted mesh data
    createMesh(vertices, indices, textures);
}

void Model::createMesh(std::vector<MeshVertex>& vertices, std::vector<unsigned int>& indices,
                       std::vector<Texture*>& textures) {
    if (std::any_of(textures.begin(), textures.end(), [](Texture* t) { return t == nullptr; })) {
        std::cout << "Warning: texture is null or textures vector is empty." << std::endl;
        return;
    }

    // Create new mesh on heap and store pointer
    Mesh* newMesh = new Mesh(std::move(vertices), std::move(indices), std::move(textures));
    this->meshes.push_back(newMesh);
}

// checks all material textures of a given type and loads the textures if they're not loaded yet.
// the required info is returned as a Texture struct.
std::vector<Texture*> Model::loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                                  std::string typeName) {
    std::vector<Texture*> textures;
    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
        aiString str;
        mat->GetTexture(type, i, &str);
        Texture* texture = Textures.getTexture(str.C_Str());
        std::cout << "Loading texture: " << str.C_Str() << std::endl;
        textures.push_back(texture);
    }
    return textures;
}

glm::vec3 Model::calculateCentroid(const std::vector<Mesh*>& meshes) {
    if (meshes.empty()) {
        return glm::vec3(1.0f);
    }

    // get rows for MatrixXd
    int rowCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        rowCount += meshes[i]->vertices.size();
    }

    // Convert vertices to Eigen format
    Eigen::MatrixXd points(rowCount, 3);
    int matrixCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        for (size_t j = 0; j < meshes[i]->vertices.size(); ++j) {
            points.row(matrixCount++) << meshes[i]->vertices[j].position.x,
                meshes[i]->vertices[j].position.y, meshes[i]->vertices[j].position.z;
        }
    }

    // Calculate centroid
    Eigen::Vector3d centroid = points.colwise().mean();

    return glm::vec3(static_cast<float>(centroid.x()), static_cast<float>(centroid.y()),
                     static_cast<float>(centroid.z()));
}

glm::mat3 Model::calculatePrincipalAxes(const std::vector<Mesh*>& meshes) {
    if (meshes.empty()) {
        return glm::mat3(1.0f);
    }

    // get rows for MatrixXd
    int rowCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        rowCount += meshes[i]->vertices.size();
    }

    // Convert vertices to Eigen format
    Eigen::MatrixXd points(rowCount, 3);
    int matrixCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        for (size_t j = 0; j < meshes[i]->vertices.size(); ++j) {
            points.row(matrixCount++) << meshes[i]->vertices[j].position.x,
                meshes[i]->vertices[j].position.y, meshes[i]->vertices[j].position.z;
        }
    }

    // Calculate centroid
    Eigen::Vector3d centroid = points.colwise().mean();

    // Center the points
    points.rowwise() -= centroid.transpose();

    // Compute covariance matrix
    Eigen::Matrix3d covariance = (points.transpose() * points) / double(points.rows() - 1);

    // Perform eigendecomposition
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigensolver(covariance);

    // Return eigenvectors (columns are the principal axes)
    Eigen::Matrix3d principleAxes = eigensolver.eigenvectors().rowwise().reverse();

    glm::mat3 output;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Note: Eigen is column-major by default, same as GLM
            output[j][i] = static_cast<float>(principleAxes(i, j));
        }
    }

    return output;
}

size_t Model::getNextID() {
    static int id = 1;
    return id++;
}

glm::mat3 Model::calculateInverseTranspose() {
    glm::mat3 mat3Model = glm::mat3(modelMatrix);

    float determinant = glm::determinant(mat3Model);

    if (std::abs(determinant) < 1e-6) {
        std::cerr << "Error: Determinant is zero, matrix is not invertible! "
                     "(calculateInverseTranspose() on object "
                  << std::endl;
        glm::mat3 identityMatrix = glm::mat3(1.0f);
        return identityMatrix;
    }

    glm::mat3 inverseMat = glm::inverse(mat3Model);
    glm::mat3 inverseTranspose = glm::transpose(inverseMat);

    return inverseTranspose;
}

GeometricData Model::calculateGeometricData() {
    GeometricData geoData;
    geoData.min = getMinCoordinates();
    geoData.max = getMaxCoordinates();
    if (meshes.size() > 1) {
        for (int i = 0; i < meshes.size(); ++i) {
            const auto* mesh = meshes[i];
            for (const auto& vertex : mesh->vertices) {
                geoData.pointCloud.push_back(
                    quickhull::Vector3(vertex.position.x, vertex.position.y, vertex.position.z));
            }
        }
    }
    return geoData;
}

void Model::useTriangleStrips(bool value) {
    for (Mesh* mesh : meshes) {
        mesh->setUseTriangleStrips(value);
    }
}

void Model::generateFallbackModel() {
    Mesh* newMesh = new Mesh();
    newMesh->setCube();

    Texture2D* fallbackTexture = new Texture2D();
    fallbackTexture->generateFallbackTexture();
    newMesh->textures.push_back(fallbackTexture);

    this->meshes.push_back(newMesh);
}
