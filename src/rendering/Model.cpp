#include "Model.hpp"
#include "ShaderProgram.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/UniformManager.hpp"

Model::Model(std::string modelPath, std::string shaderType)
    :   modelPath(modelPath), shaderType(shaderType),
        modelMatrix(glm::mat4), inverseTranspose(glm::mat3),
        modelID(Model::getNextID()), uniformManager(new UniformManager()) 
{
    loadModel();
}

void Model::Draw() 
{
    for (auto& mesh : meshes) {
        Uniform.setUniform(Display.getModelShader(), "model", modelMatrix, modelID);
        Uniform.setUniform(Display.getModelShader()), "inverseTranspose", calculateInverseTranspose();
        mesh.render(); 
    }
}

float* Model::getMaxCoordinates() { 
    float* temp = new float[3];
    temp[0] = max[0];
    temp[1] = max[1];
    temp[2] = max[2];

    return temp;
}

float* Model::getMinCoordinates() {


    float* temp = new float[3];
    temp[0] = min[0];
    temp[1] = min[1];
    temp[2] = min[2];

    return temp;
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

    // processes a node in a recursive fashion. Processes each individual mesh located at the node and repeats this process on its children nodes (if any).
void Model::processNode(aiNode *node, const aiScene *scene) {
    // process each mesh located at the current node
    for(unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        // the node object only contains indices to index the actual objects in the scene. 
        // the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }
    // after we've processed all of the meshes (if any) we then recursively process each of the children nodes
    for(unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }

}

Mesh Model::processMesh(aiMesh *mesh, const aiScene *scene) {
    // data to fill
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;

    // walk through each of the mesh's vertices
    for(unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        MeshVertex vertex;
        glm::vec3 vector; // we declare a placeholder vector since assimp uses its own vector class that doesn't directly convert to glm's vec3 class so we transfer the data to this placeholder glm::vec3 first.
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
        if (mesh->HasNormals())
        {
            vector.x = mesh->mNormals[i].x;
            vector.y = mesh->mNormals[i].y;
            vector.z = mesh->mNormals[i].z;
            vertex.normal = vector;
        }
        // texture coordinates
        if(mesh->mTextureCoords[0]) // does the mesh contain texture coordinates?
        {
            glm::vec2 vec;
            // a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't 
            // use models where a vertex can have multiple texture coordinates so we always take the first set (0).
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
        }
        else
            vertex.texCoords = glm::vec2(0.0f, 0.0f);

        vertices.push_back(vertex);
    }
    // now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex indices.
    for(unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        // retrieve all indices of the face and store them in the indices vector
        for(unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);        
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
    std::vector<Texture*> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
    // 2. specular maps
    std::vector<Texture*> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    // 3. normal maps
    std::vector<Texture*> normalMaps = loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
    // 4. height maps
    std::vector<Texture*> heightMaps = loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());
    
    // return a mesh object created from the extracted mesh data
     return createMesh(vertices, indices, textures);
}

constexpr uint64_t hash(std::string_view str) {
    uint64_t hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

Mesh Model::createMesh(
        std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, 
        std::vector<Texture*> textures) {
            
            ShaderProgram* shader;

            switch (hash(shaderType)) {
                case hash("model"):
                    shader = Display.getModelShader();
                    break;
                case hash("light"):
                    shader = Display.getLightShader();
                    break;
                case hash("terrain"):
                    shader = Display.getTerrainShader();
                    break;
                case hash("sky"):
                    shader = Display.getSkyShader();
                    break;
                case hash("particle"):
                    shader = Display.getParticleShader();
                    break;
            }
            
            Mesh mesh(vertices, indices, textures, shader);

            return mesh;
}

    // checks all material textures of a given type and loads the textures if they're not loaded yet.
    // the required info is returned as a Texture struct.
std::vector<Texture*> Model::loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
    std::vector<Texture*> textures;
    for(unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);
        // check if texture was loaded before and if so, continue to next iteration: skip loading a new texture
        bool skip = false;
        for(unsigned int j = 0; j < textures_loaded.size(); j++)
        {
            if(std::strcmp(textures_loaded[j]->path.data(), str.C_Str()) == 0)
            {
                textures.push_back(textures_loaded[j]);
                skip = true; // a texture with the same filepath has already been loaded, continue to next one. (optimization)
                break;
            }
        }
        if(!skip) 
        {   // if texture hasn't been loaded already, load it
            Texture* texture = new Texture;
            texture->loadTexture2D(str.C_Str());
            texture->type = typeName;
            texture->path = str.C_Str();
            textures.push_back(texture);
            textures_loaded.push_back(texture);  // store it as texture loaded for entire model, to ensure we won't unnecessary load duplicate textures.
    }
        }
    return textures;
}

glm::vec3 Model::calculateCentroid(const std::vector<Mesh>& meshes) {
    if (meshes.empty()) {
        return glm::vec3(1.0f);
    }

    // get rows for MatrixXd
    int rowCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
            rowCount += meshes[i].vertices.size();
    }

    // Convert vertices to Eigen format
    Eigen::MatrixXd points(rowCount, 3);
    int matrixCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        for (size_t j = 0; j < meshes[i].vertices.size(); ++j) {
            points.row(matrixCount++) << meshes[i].vertices[j].position.x, meshes[i].vertices[j].position.y, meshes[i].vertices[j].position.z;
        }
    }

    // Calculate centroid
    Eigen::Vector3d centroid = points.colwise().mean();

    return glm::vec3(
            static_cast<float>(centroid.x()),
            static_cast<float>(centroid.y()),
            static_cast<float>(centroid.z()));
            
}

glm::mat3 Model::calculatePrincipalAxes(const std::vector<Mesh>& meshes) {
    if (meshes.empty()) {
        return glm::mat3(1.0f);
    }

    // get rows for MatrixXd
    int rowCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
            rowCount += meshes[i].vertices.size();
    }

    // Convert vertices to Eigen format
    Eigen::MatrixXd points(rowCount, 3);
    int matrixCount = 0;
    for (size_t i = 0; i < meshes.size(); i++) {
        for (size_t j = 0; j < meshes[i].vertices.size(); ++j) {
            points.row(matrixCount++) << meshes[i].vertices[j].position.x, meshes[i].vertices[j].position.y, meshes[i].vertices[j].position.z;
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

void registerUniforms() {
    Uniform.setUniform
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