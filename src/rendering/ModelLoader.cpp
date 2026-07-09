#include "ModelLoader.hpp"

#include "components/rendering/InstancedRenderable.hpp"
#include "components/rendering/Renderable.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/InstancedMesh.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/Mesh.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderType.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

void PrintNode(const aiNode* node, int depth = 0) {
    std::string indent(depth * 2, ' ');
    std::cout << indent << node->mName.C_Str() << " (meshes: " << node->mNumMeshes << ")\n";
    for (unsigned i = 0; i < node->mNumChildren; ++i) PrintNode(node->mChildren[i], depth + 1);
}

void ModelLoader::create(const std::string& name, const std::string& path, ShaderType shaderType,
                         RenderLayer renderLayer, ModelType type,
                         std::vector<std::pair<std::string, std::string>> uniforms) {
    const aiScene* scene =
        importer.ReadFile(path.c_str(), aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                                            aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
        std::cout << "Skipping scene entry \"" << name << "\" (" << path << ")" << std::endl;
        return;
    }

    GLuint shaderId = Display.getShaderIdFromShaderType(shaderType);

    for (unsigned int i = 0; i < scene->mRootNode->mNumChildren; i++) {
        if (type == ModelType::Single) {
            auto modelPtr = std::make_unique<Model>();
            modelPtr->modelPath = path;
            modelPtr->directory =
                modelPtr->modelPath.substr(0, modelPtr->modelPath.find_last_of('/'));
            processNode(modelPtr.get(), scene->mRootNode->mChildren[i], scene, type);

            for (auto& mesh : modelPtr->meshes) {
                for (auto& texture : mesh->textures) {
                    for (const auto& uniform : uniforms) {
                        if (uniform.first == texture->name) {
                            texture->setUniform(uniform.second);
                        }
                    }
                }
            }

            auto e = Registry.create();
            Registry.emplace<Renderable>(e, modelPtr.get(), shaderId, renderLayer, true);
            entities[name].push_back(e);

            models.push_back(std::move(modelPtr));
        }
        if (type == ModelType::Instanced) {
            auto instancedModelPtr = std::make_unique<InstancedModel>();
            instancedModelPtr->modelPath = path;
            instancedModelPtr->directory = instancedModelPtr->modelPath.substr(
                0, instancedModelPtr->modelPath.find_last_of('/'));
            processNode(instancedModelPtr.get(), scene->mRootNode->mChildren[i], scene, type);

            for (auto& mesh : instancedModelPtr->instancedMeshes) {
                for (auto& texture : mesh.textures) {
                    for (const auto& uniform : uniforms) {
                        if (uniform.first == texture->name) {
                            texture->setUniform(uniform.second);
                        }
                    }
                }
            }

            auto e = Registry.create();
            Registry.emplace<InstancedRenderable>(e, instancedModelPtr.get(), shaderId,
                                                  renderLayer, true);
            entities[name].push_back(e);

            instancedModels.push_back(std::move(instancedModelPtr));
        }
    }
}

void ModelLoader::loadScene(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open scene file " << path << std::endl;
        return;
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    rapidjson::Document doc;
    doc.Parse(content.c_str(), content.length());
    if (!doc.IsObject()) {
        std::cerr << "Error: Scene file " << path << " is not a JSON object" << std::endl;
        return;
    }

    for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it) {
        const std::string name = it->name.GetString();
        const rapidjson::Value& entry = it->value;

        std::string modelPath = Config::ProjectRootDir + entry["path"].GetString();
        ShaderType shaderType = shaderTypeFromString(entry["shaderType"].GetString());
        RenderLayer renderLayer = renderLayerFromString(entry["renderLayer"].GetString());
        ModelType type = modelTypeFromString(entry["modelType"].GetString());

        std::vector<std::pair<std::string, std::string>> uniforms;
        if (entry.HasMember("uniforms") && entry["uniforms"].IsObject()) {
            uniforms = parseUniforms(entry["uniforms"]);
        }

        create(name, modelPath, shaderType, renderLayer, type, uniforms);
    }
}

std::vector<std::pair<std::string, std::string>> ModelLoader::parseUniforms(
    const rapidjson::Value& value) {
    std::vector<std::pair<std::string, std::string>> uniforms;
    for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it) {
        uniforms.emplace_back(it->name.GetString(), it->value.GetString());
    }
    return uniforms;
}

void ModelLoader::processNode(Model* model, aiNode* node, const aiScene* scene, ModelType type) {
    // process each mesh located at the current node
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        processMesh(model, mesh, scene, type);
    }
    // after we've processed all of the meshes (if any) we then recursively process each of the
    // children nodes
    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        processNode(model, node->mChildren[i], scene, type);
    }
}

void ModelLoader::processMesh(Model* model, aiMesh* mesh, const aiScene* scene, ModelType type) {
    // data to fill
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;

    // walk through each of the mesh's vertices
    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        MeshVertex vertex;
        glm::vec3 vector;

        // positions
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;

        // Get OBB values (min/max on each axis)
        if (model->min[0] == std::numeric_limits<float>::infinity()) {
            model->min[0] = model->max[0] = vector.x;
            model->min[1] = model->max[1] = vector.y;
            model->min[2] = model->max[2] = vector.z;
        } else {
            // Update min/max for subsequent vertices
            model->min[0] = std::min(model->min[0], vector.x);
            model->max[0] = std::max(model->max[0], vector.x);
            model->min[1] = std::min(model->min[1], vector.y);
            model->max[1] = std::max(model->max[1], vector.y);
            model->min[2] = std::min(model->min[2], vector.z);
            model->max[2] = std::max(model->max[2], vector.z);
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
    // now walk through each of the mesh's faces and retrieve the corresponding vertex indices.
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++) indices.push_back(face.mIndices[j]);
    }
    // process materials
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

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

    createMesh(model, vertices, indices, textures, type);
}

void ModelLoader::createMesh(Model* model, std::vector<MeshVertex>& vertices,
                             std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                             ModelType type) {
    if (std::any_of(textures.begin(), textures.end(), [](Texture* t) { return t == nullptr; })) {
        std::cout << "Warning: texture is null or textures vector is empty." << std::endl;
        return;
    }

    if (type == ModelType::Instanced) {
        auto* instancedModel = static_cast<InstancedModel*>(model);
        instancedModel->instancedMeshes.emplace_back(std::move(vertices), std::move(indices),
                                                      std::move(textures));
        return;
    }

    // Create new mesh on heap and store pointer
    Mesh* newMesh = new Mesh(std::move(vertices), std::move(indices), std::move(textures));
    model->meshes.push_back(newMesh);
}

// checks all material textures of a given type and loads the textures if they're not loaded yet.
// the required info is returned as a Texture struct.
std::vector<Texture*> ModelLoader::loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                                        std::string typeName) {
    std::vector<Texture*> textures;
    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
        aiString str;
        std::string textureUniform;
        mat->GetTexture(type, i, &str);
        if (type == aiTextureType_DIFFUSE) {
            textureUniform = "texture_diffuse";
        } else if (type == aiTextureType_SPECULAR) {
            textureUniform = "texture_specular";
        } else if (type == aiTextureType_HEIGHT) {
            textureUniform = "texture_height";
        } else if (type == aiTextureType_AMBIENT) {
            textureUniform = "texture_ambient";
        } else if (type == aiTextureType_NORMALS) {
            textureUniform = "texture_normal";
        }
        Texture* texture = Textures.getTexture(str.C_Str());
        texture->setUniform(textureUniform);
        std::cout << "Loading texture: " << str.C_Str() << std::endl;
        textures.push_back(texture);
    }
    return textures;
}