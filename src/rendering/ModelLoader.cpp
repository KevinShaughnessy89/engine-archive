#include "ModelLoader.hpp"

#include <assimp/postprocess.h>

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

ModelLoader::ModelLoader() = default;
ModelLoader::~ModelLoader() = default;

void ModelLoader::create(const std::string& name, const std::string& path, ShaderType shaderType,
                         RenderLayer renderLayer, ModelType type,
                         std::vector<std::pair<std::string, std::string>> uniforms,
                         std::unordered_map<std::string, MaterialTextureOverride> materialData) {
    importer.SetPropertyFloat(AI_CONFIG_GLOBAL_SCALE_FACTOR_KEY, 1.0f);  // target: 1 unit = 1 meter

    const aiScene* scene = importer.ReadFile(
        path.c_str(), aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_GlobalScale |
                          aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
        std::cout << "Skipping scene entry \"" << name << "\" (" << path << ")" << std::endl;
        return;
    }

    // PrintScene(scene, true);

    GLuint shaderId = Display.getShaderIdFromShaderType(shaderType);

    for (unsigned int i = 0; i < scene->mRootNode->mNumChildren; i++) {
        if (type == ModelType::Single) {
            auto modelPtr = std::make_unique<Model>();
            modelPtr->modelPath = path;
            modelPtr->name = name;
            modelPtr->directory =
                modelPtr->modelPath.substr(0, modelPtr->modelPath.find_last_of('/'));
            auto& firstNode =
                scene->mRootNode->mNumMeshes > 0
                    ? scene->mRootNode
                    : scene->mRootNode
                          ->mChildren[i];  // not all files organize meshes under the root node, so
                                           // we check if the root node has meshes first
            processNode(modelPtr.get(), firstNode, scene, materialData);

            if (!modelPtr->meshes.empty()) {
                auto e = Registry.create();
                Registry.emplace<Renderable>(e, modelPtr.get(), shaderId, renderLayer, true);
                entities[name].push_back(e);

                models.push_back(std::move(modelPtr));
            }
        }
        if (type == ModelType::Instanced) {
            auto instancedModelPtr = std::make_unique<InstancedModel>();
            instancedModelPtr->modelPath = path;
            instancedModelPtr->directory = instancedModelPtr->modelPath.substr(
                0, instancedModelPtr->modelPath.find_last_of('/'));
            processNode(instancedModelPtr.get(), scene->mRootNode->mChildren[i], scene,
                        materialData);

            if (!instancedModelPtr->instancedMeshes.empty()) {
                auto e = Registry.create();
                Registry.emplace<InstancedRenderable>(e, instancedModelPtr.get(), shaderId,
                                                      renderLayer, true);
                entities[name].push_back(e);

                instancedModels.push_back(std::move(instancedModelPtr));
            }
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

        std::unordered_map<std::string, MaterialTextureOverride> materialTextureOverrides;
        if (entry.HasMember("materials") && entry["materials"].IsArray()) {
            for (const auto& matEntry : entry["materials"].GetArray()) {
                if (!matEntry.HasMember("material") || !matEntry.HasMember("textures") ||
                    !matEntry["textures"].IsArray()) {
                    continue;
                }

                MaterialTextureOverride override;
                override.material = matEntry["material"].GetString();
                for (const auto& texEntry : matEntry["textures"].GetArray()) {
                    if (texEntry.HasMember("texture") && texEntry.HasMember("uniform")) {
                        override.textures.push_back(MaterialTextureEntry{
                            texEntry["texture"].GetString(), texEntry["uniform"].GetString()});
                    }
                }
                materialTextureOverrides[override.material] = std::move(override);
            }
        }

        create(name, modelPath, shaderType, renderLayer, type, uniforms, materialTextureOverrides);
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

template <typename ModelT>
void ModelLoader::processNode(
    ModelT* model, aiNode* node, const aiScene* scene,
    const std::unordered_map<std::string, MaterialTextureOverride>& materialData) {
    // process each mesh located at the current node
    glm::mat4 transform = glm::transpose(glm::make_mat4(&node->mTransformation.a1));
    model->transform = transform;
    // Correct matrix for normals/tangents under non-uniform scale:
    glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(transform)));
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        processMesh(model, mesh, scene, transform, normalMatrix, materialData);
    }
    // after we've processed all of the meshes (if any) we then recursively process each of the
    // children nodes
    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        processNode(model, node->mChildren[i], scene, materialData);
    }
}

template <typename ModelT>
void ModelLoader::processMesh(
    ModelT* model, aiMesh* mesh, const aiScene* scene, const glm::mat4& transform,
    const glm::mat3& normalMatrix,
    const std::unordered_map<std::string, MaterialTextureOverride>& materialData) {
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

        vertex.position = transform * glm::vec4(vector, 1.0);

        // Get OBB values (min/max on each axis), in the same transformed space as vertex.position
        if (model->min[0] == std::numeric_limits<float>::infinity()) {
            model->min[0] = model->max[0] = vertex.position.x;
            model->min[1] = model->max[1] = vertex.position.y;
            model->min[2] = model->max[2] = vertex.position.z;
        } else {
            // Update min/max for subsequent vertices
            model->min[0] = std::min(model->min[0], vertex.position.x);
            model->max[0] = std::max(model->max[0], vertex.position.x);
            model->min[1] = std::min(model->min[1], vertex.position.y);
            model->max[1] = std::max(model->max[1], vertex.position.y);
            model->min[2] = std::min(model->min[2], vertex.position.z);
            model->max[2] = std::max(model->max[2], vertex.position.z);
        }
        // normals
        if (mesh->HasNormals()) {
            vector.x = mesh->mNormals[i].x;
            vector.y = mesh->mNormals[i].y;
            vector.z = mesh->mNormals[i].z;
            vertex.normal = glm::normalize(normalMatrix * vector);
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
            vertex.tangent = glm::normalize(normalMatrix * vector);
            // bitangent
            vector.x = mesh->mBitangents[i].x;
            vector.y = mesh->mBitangents[i].y;
            vector.z = mesh->mBitangents[i].z;
            vertex.bitangent = glm::normalize(normalMatrix * vector);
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
    aiString name;

    material->Get(AI_MATKEY_NAME, name);
    std::string materialName = name.C_Str();

    auto materialIt = materialData.find(materialName);

    if (materialIt != materialData.end()) {
        for (const auto& texEntry : materialIt->second.textures) {
            Texture* tex = Textures.getTexture(texEntry.texture);
            tex->setUniform(texEntry.uniform);
            textures.push_back(tex);
        }
    } else {
        std::cerr << "Invalid material " << materialName << " passed to " << model->name << "\n";
    }

    createMesh(model, vertices, indices, textures, materialName);
}

void ModelLoader::createMesh(Model* model, std::vector<MeshVertex>& vertices,
                             std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                             std::string material) {
    if (std::any_of(textures.begin(), textures.end(), [](Texture* t) { return t == nullptr; })) {
        std::cout << "Warning: a texture for material \"" << material << "\" is null." << std::endl;
        return;
    }
    if (textures.empty()) {
        std::cout << "Warning: no textures resolved for material \"" << material << "\"."
                  << std::endl;
    }

    auto mesh =
        std::make_unique<Mesh>(std::move(vertices), std::move(indices), std::move(textures));
    mesh->material = material;
    model->meshes.push_back(std::move(mesh));
}

void ModelLoader::createMesh(InstancedModel* model, std::vector<MeshVertex>& vertices,
                             std::vector<unsigned int>& indices, std::vector<Texture*>& textures,
                             std::string material) {
    if (std::any_of(textures.begin(), textures.end(), [](Texture* t) { return t == nullptr; })) {
        std::cout << "Warning: a texture for material \"" << material << "\" is null." << std::endl;
        return;
    }
    if (textures.empty()) {
        std::cout << "Warning: no textures resolved for material \"" << material << "\"."
                  << std::endl;
    }

    auto mesh = InstancedMesh(std::move(vertices), std::move(indices), std::move(textures));
    mesh.material = material;

    model->instancedMeshes.push_back(std::move(mesh));
}

// checks all material textures of a given type and loads the textures if they're not loaded yet.
// the required info is returned as a Texture struct.
std::vector<Texture*> ModelLoader::loadMaterialTextures(aiMaterial* mat, aiTextureType type) {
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

Renderable& ModelLoader::getRenderable(const std::string& name, int index) {
    if (entities[name].empty()) {
        throw("ERROR: no renderables at key " + name + "\n");
    }
    auto* renderable = Registry.try_get<Renderable>(entities[name][index]);

    if (renderable)
        return *renderable;
    else
        throw("ERROR: no renderable at key " + name + " index " + std::to_string(index) + "\n");
}

InstancedRenderable& ModelLoader::getInstancedRenderable(const std::string& name, int index) {
    if (entities[name].empty()) {
        throw("ERROR: no instanced renderables at key " + name + "\n");
    }
    auto* instancedRenderable = Registry.try_get<InstancedRenderable>(entities[name][index]);

    if (instancedRenderable)
        return *instancedRenderable;
    else
        throw("ERROR: no instanced renderable at key " + name + " index " + std::to_string(index) +
              "\n");
}

Model* ModelLoader::getModel(const std::string& name, int index) {
    if (index < 0 || index >= models.size()) {
        throw("ERROR: model index out of bounds for key " + name + "\n");
    }
    auto* model = entities[name].empty()
                      ? nullptr
                      : Registry.try_get<Renderable>(entities[name][index])->model;
    if (model)
        return model;
    else
        throw("ERROR: no model at key " + name + " index " + std::to_string(index) + "\n");
}

InstancedModel* ModelLoader::getInstancedModel(const std::string& name, int index) {
    if (index < 0 || index >= instancedModels.size()) {
        throw("ERROR: instanced model index out of bounds for key " + name + "\n");
    }
    auto* instancedModel =
        entities[name].empty()
            ? nullptr
            : Registry.try_get<InstancedRenderable>(entities[name][index])->model;
    if (instancedModel)
        return instancedModel;
    else
        throw("ERROR: no instanced model at key " + name + " index " + std::to_string(index) +
              "\n");
}

entt::entity ModelLoader::getEntity(const std::string& name, int index) {
    if (index < 0 || index >= entities[name].size()) {
        throw("ERROR: entity index out of bounds for key " + name + "\n");
    }
    entt::entity e = entities[name][index];

    if (Registry.valid(e))
        return e;
    else
        throw("ERROR: no entity at key " + name + " index " + std::to_string(index) + "\n");
}

// Assimp's aiMetadata entries are variant-typed; this switches on the stored type
// and prints accordingly. Needed because mMetaData->Get<T> requires knowing T up front,
// but here we're iterating blind.

void ModelLoader::PrintMetadataEntry(const aiMetadata* meta, unsigned i) {
    const std::string key = meta->mKeys[i].C_Str();
    const aiMetadataEntry& entry = meta->mValues[i];

    std::cout << "    " << key << " = ";
    switch (entry.mType) {
        case AI_BOOL:
            std::cout << (*static_cast<bool*>(entry.mData) ? "true" : "false");
            break;
        case AI_INT32:
            std::cout << *static_cast<int32_t*>(entry.mData);
            break;
        case AI_UINT64:
            std::cout << *static_cast<uint64_t*>(entry.mData);
            break;
        case AI_FLOAT:
            std::cout << *static_cast<float*>(entry.mData);
            break;
        case AI_DOUBLE:
            std::cout << *static_cast<double*>(entry.mData);
            break;
        case AI_AISTRING:
            std::cout << static_cast<aiString*>(entry.mData)->C_Str();
            break;
        case AI_AIVECTOR3D: {
            auto* v = static_cast<aiVector3D*>(entry.mData);
            std::cout << "(" << v->x << ", " << v->y << ", " << v->z << ")";
            break;
        }
        default:
            std::cout << "<unhandled metadata type: " << entry.mType << ">";
    }
    std::cout << "\n";
}

void ModelLoader::PrintSceneMetadata(const aiScene* scene) {
    std::cout << "=== Scene Metadata ===\n";
    if (!scene->mMetaData || scene->mMetaData->mNumProperties == 0) {
        std::cout << "  (none)\n";
        return;
    }
    for (unsigned i = 0; i < scene->mMetaData->mNumProperties; ++i) {
        PrintMetadataEntry(scene->mMetaData, i);
    }
}

void ModelLoader::PrintMaterialSummary(const aiScene* scene) {
    std::cout << "=== Materials (" << scene->mNumMaterials << ") ===\n";
    for (unsigned i = 0; i < scene->mNumMaterials; ++i) {
        aiString name;
        scene->mMaterials[i]->Get(AI_MATKEY_NAME, name);
        std::cout << "  [" << i << "] " << name.C_Str() << "\n";
    }
}

void ModelLoader::PrintMeshSummary(const aiScene* scene, bool detailed) {
    std::cout << "=== Meshes (" << scene->mNumMeshes << ") ===\n";
    for (unsigned i = 0; i < scene->mNumMeshes; ++i) {
        const aiMesh* mesh = scene->mMeshes[i];
        std::cout << "  [" << i << "] \"" << mesh->mName.C_Str() << "\""
                  << "  verts=" << mesh->mNumVertices << "  faces=" << mesh->mNumFaces
                  << "  material=" << mesh->mMaterialIndex << "\n";

        if (!detailed) continue;

        // AABB — the single most useful number for catching scale bugs like the one you just hit
        aiVector3D mn(FLT_MAX, FLT_MAX, FLT_MAX), mx(-FLT_MAX, -FLT_MAX, -FLT_MAX);
        for (unsigned v = 0; v < mesh->mNumVertices; ++v) {
            const aiVector3D& p = mesh->mVertices[v];
            mn.x = std::min(mn.x, p.x);
            mn.y = std::min(mn.y, p.y);
            mn.z = std::min(mn.z, p.z);
            mx.x = std::max(mx.x, p.x);
            mx.y = std::max(mx.y, p.y);
            mx.z = std::max(mx.z, p.z);
        }
        aiVector3D extent = mx - mn;
        std::cout << "      AABB min(" << mn.x << ", " << mn.y << ", " << mn.z << ")"
                  << " max(" << mx.x << ", " << mx.y << ", " << mx.z << ")"
                  << " extent(" << extent.x << ", " << extent.y << ", " << extent.z << ")\n";

        std::cout << "      hasNormals=" << (mesh->HasNormals() ? "y" : "n")
                  << " hasUVs=" << (mesh->HasTextureCoords(0) ? "y" : "n")
                  << " hasTangents=" << (mesh->HasTangentsAndBitangents() ? "y" : "n")
                  << " hasBones=" << mesh->mNumBones << "\n";
    }
}

void ModelLoader::PrintNode(const aiNode* node, int depth, bool detailed) {
    std::string indent(depth * 2, ' ');
    std::cout << indent << node->mName.C_Str() << " (meshes: " << node->mNumMeshes;

    if (node->mNumMeshes > 0) {
        std::cout << " -> [";
        for (unsigned i = 0; i < node->mNumMeshes; ++i) {
            std::cout << node->mMeshes[i];
            if (i + 1 < node->mNumMeshes) std::cout << ", ";
        }
        std::cout << "]";
    }
    std::cout << ")\n";

    if (detailed) {
        const aiMatrix4x4& t = node->mTransformation;
        std::cout << indent << "  transform: "
                  << "[" << t.a1 << " " << t.a2 << " " << t.a3 << " " << t.a4 << "]  "
                  << "[" << t.b1 << " " << t.b2 << " " << t.b3 << " " << t.b4 << "]  "
                  << "[" << t.c1 << " " << t.c2 << " " << t.c3 << " " << t.c4 << "]\n";

        // Decompose so you don't have to mentally parse a raw 4x4 for scale/rotation issues
        aiVector3D scale, rotationEuler, translation;
        aiQuaternion rotation;
        t.Decompose(scale, rotation, translation);
        std::cout << indent << "  scale(" << scale.x << ", " << scale.y << ", " << scale.z << ")"
                  << "  translation(" << translation.x << ", " << translation.y << ", "
                  << translation.z << ")\n";
    }

    for (unsigned i = 0; i < node->mNumChildren; ++i)
        PrintNode(node->mChildren[i], depth + 1, detailed);
}

void ModelLoader::PrintScene(const aiScene* scene, bool detailed) {
    std::cout << "\n########## Assimp Scene Dump ##########\n";
    PrintSceneMetadata(scene);
    if (detailed) PrintMaterialSummary(scene);
    PrintMeshSummary(scene, detailed);
    std::cout << "=== Node Hierarchy ===\n";
    PrintNode(scene->mRootNode, 0, detailed);
    std::cout << "########################################\n\n";
}