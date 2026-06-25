#include "collision/shapes/ColliderFactory.hpp"
#include "core/PrecompiledHeader.hpp"
#include "ResourceManager.hpp"

#include <chrono>

#include "ai/Enemy.hpp"
#include "ai/EnemyManager.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/PhysicsObject.hpp"
#include "physics/Projectile.hpp"
#include "physics/ProjectileManager.hpp"
#include "physics/StaticObject.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/Camera.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/LightManager.hpp"
#include "rendering/LightSource.hpp"
#include "rendering/Model.hpp"

ResourceManager::ResourceManager() {
    std::cout << "[ResourceManager] Loading Object JSON from " << Config::ObjectPath << "\n";
    loadJSONFromFile(Config::ProjectRootDir + "/" + Config::ObjectPath, object);
    std::cout << "[ResourceManager] Loaded Object JSON\n";

    std::cout << "[ResourceManager] Loading Projectile JSON from " << Config::ProjectilePath
              << "\n";
    loadJSONFromFile(Config::ProjectRootDir + "/" + Config::ProjectilePath, projectile);
    std::cout << "[ResourceManager] Loaded Projectile JSON\n";

    std::cout << "[ResourceManager] Loading Light JSON from " << Config::LightPath << "\n";
    loadJSONFromFile(Config::ProjectRootDir + "/" + Config::LightPath, light);
    std::cout << "[ResourceManager] Loaded Light JSON\n";

    std::cout << "[ResourceManager] Loading Camera JSON from " << Config::CameraPath << "\n";
    loadJSONFromFile(Config::ProjectRootDir + "/" + Config::CameraPath, camera);
    std::cout << "[ResourceManager] Loaded Camera JSON\n";

    std::cout << "[Enemy] Loading Enemy JSON from " << Config::EnemyPath << "\n";
    loadJSONFromFile(Config::ProjectRootDir + "/" + Config::EnemyPath, enemy);
    std::cout << "[ResourceManager] Loaded Enemy JSON\n";

    std::cout << "[ResourceManager] Parsing Object Registry\n";
    this->ObjectRegistry = parseObjectsFromJSON(object);
    std::cout << "[ResourceManager] Parsed Object Registry\n";

    std::cout << "[ResourceManager] Parsing Projectile Registry\n";
    this->ProjectileRegistry = parseProjectilesFromJSON(projectile);
    std::cout << "[ResourceManager] Parsed Projectile Registry\n";

    std::cout << "[ResourceManager] Parsing Light Source Registry\n";
    this->LightSourceRegistry = parseLightSourcesFromJSON(light);
    std::cout << "[ResourceManager] Parsed Light Source Registry\n";

    std::cout << "[Enemy] Parsing Enemy Registry\n";
    this->EnemyRegistry = parseEnemiesFromJSON(enemy);
    std::cout << "[ResourceManager] Parsed Enemy Registry\n";

    // std::cout << "[ResourceManager] Parsing Environment Registry\n";
    // this->EnvironmentRegistry = parseEnvironmentFromJSON(environment);
    // std::cout << "[ResourceManager] Parsed Environment Registry\n";

    std::cout << "[ResourceManager] Finished constructor\n";
}

bool ResourceManager::loadJSONFromFile(const std::string& filename, rapidjson::Document& doc) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return false;
    }

    std::string content;
    std::string line;
    while (std::getline(file, line)) {
        content.append(line + "\n");
    }
    file.close();

    doc.Parse(content.c_str(), content.length());
    return doc.IsObject() || doc.IsArray();
}

std::unordered_set<ObjectAsset> ResourceManager::parseObjectsFromJSON(
    const rapidjson::Document& doc) {
    std::unordered_set<ObjectAsset> objects;
    const rapidjson::Value& objectsArray = doc;

    for (rapidjson::SizeType i = 0; i < objectsArray.Size(); i++) {
        const rapidjson::Value& object = objectsArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }
        ObjectAsset gameAsset;
        gameAsset.UID = object["UID"].GetString();
        gameAsset.filepath = object["filepath"].GetString();
        gameAsset.inverseMass = object["inverseMass"].GetFloat();
        gameAsset.staticFlag = object["staticFlag"].GetInt();
        const rapidjson::Value& position = object["position"];
        gameAsset.position.x = position[0].GetFloat();
        gameAsset.position.y = position[1].GetFloat();
        gameAsset.position.z = position[2].GetFloat();
        gameAsset.boundingVolume = getShapeTypeFromJSON(object);
        objects.insert(gameAsset);
    }
    return objects;
}

std::unordered_set<ProjectileAsset> ResourceManager::parseProjectilesFromJSON(
    const rapidjson::Document& doc) {
    std::unordered_set<ProjectileAsset> projectiles;
    const rapidjson::Value& projectileArray = doc;

    for (rapidjson::SizeType i = 0; i < projectileArray.Size(); i++) {
        const rapidjson::Value& object = projectileArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }

        ProjectileAsset gameAsset;
        gameAsset.UID = object["UID"].GetString();
        gameAsset.inverseMass = object["inverseMass"].GetFloat();
        gameAsset.filepath = object["filepath"].GetString();
        const rapidjson::Value& velocity = object["velocity"];
        gameAsset.velocity = object["velocity"].GetFloat();
        gameAsset.acceleration = object["acceleration"].GetFloat();
        gameAsset.force = object["force"].GetFloat();
        gameAsset.staticFlag = object["staticFlag"].GetInt();
        const rapidjson::Value& position = object["position"];
        gameAsset.position.x = position[0].GetFloat();
        gameAsset.position.y = position[1].GetFloat();
        gameAsset.position.z = position[2].GetFloat();
        gameAsset.boundingVolume = getShapeTypeFromJSON(object);
        projectiles.insert(gameAsset);
    }
    return projectiles;
}

std::unordered_set<EnvironmentAsset> ResourceManager::parseEnvironmentFromJSON(
    const rapidjson::Document& doc) {
    std::unordered_set<EnvironmentAsset> environment;
    const rapidjson::Value& environmentArray = doc;
    for (rapidjson::SizeType i = 0; i < environmentArray.Size(); i++) {
        const rapidjson::Value& object = environmentArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }

        EnvironmentAsset gameAsset;
        gameAsset.UID = object["UID"].GetString();
        gameAsset.boundingVolume = object["boundingVolume"].GetString();
        gameAsset.texturePath = object["texturePath"].GetString();
        gameAsset.type = object["type"].GetString();
        gameAsset.size = object["size"].GetFloat();
        gameAsset.xOffset = object["xOffset"].GetFloat();
        gameAsset.yOffset = object["yOffset"].GetFloat();
        gameAsset.zOffset = object["zOffset"].GetFloat();
        environment.insert(gameAsset);
    }
    return environment;
}

std::unordered_set<EnemyAsset> ResourceManager::parseEnemiesFromJSON(
    const rapidjson::Document& doc) {
    std::unordered_set<EnemyAsset> enemies;
    const rapidjson::Value& enemyArray = doc;
    for (rapidjson::SizeType i = 0; i < enemyArray.Size(); i++) {
        const rapidjson::Value& object = enemyArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }

        EnemyAsset gameAsset;
        gameAsset.UID = object["UID"].GetString();
        gameAsset.boundingVolume = getShapeTypeFromJSON(object);
        gameAsset.filepath = object["filepath"].GetString();
        gameAsset.health = object["health"].GetInt();
        const rapidjson::Value& position = object["position"];
        gameAsset.position.x = position[0].GetFloat();
        gameAsset.position.y = position[1].GetFloat();
        gameAsset.position.z = position[2].GetFloat();
        gameAsset.inverseMass = object["inverseMass"].GetFloat();
        enemies.insert(gameAsset);
    }
    return enemies;
}

std::unordered_set<LightAsset> ResourceManager::parseLightSourcesFromJSON(
    const rapidjson::Document& doc) {
    std::unordered_set<LightAsset> lights;
    const rapidjson::Value& lightArray = doc;

    for (rapidjson::SizeType i = 0; i < lightArray.Size(); i++) {
        const rapidjson::Value& object = lightArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }

        LightAsset gameAsset;
        gameAsset.UID = object["UID"].GetString();
        gameAsset.filepath = object["filepath"].GetString();
        gameAsset.inverseMass = object["inverseMass"].GetFloat();
        gameAsset.initialAcceleration = object["initialAcceleration"].GetFloat();
        gameAsset.staticFlag = object["staticFlag"].GetInt();
        const rapidjson::Value& position = object["position"];
        gameAsset.position.x = position[0].GetFloat();
        gameAsset.position.y = position[1].GetFloat();
        gameAsset.position.z = position[2].GetFloat();
        gameAsset.type = object["type"].GetInt();
        const rapidjson::Value& direction = object["direction"];
        gameAsset.direction.x = direction[0].GetFloat();
        gameAsset.direction.y = direction[1].GetFloat();
        gameAsset.direction.z = direction[2].GetFloat();
        const rapidjson::Value& ambient = object["ambient"];
        gameAsset.ambient.x = ambient[0].GetFloat();
        gameAsset.ambient.y = ambient[1].GetFloat();
        gameAsset.ambient.z = ambient[2].GetFloat();
        const rapidjson::Value& diffuse = object["diffuse"];
        gameAsset.diffuse.x = diffuse[0].GetFloat();
        gameAsset.diffuse.y = diffuse[1].GetFloat();
        gameAsset.diffuse.z = diffuse[2].GetFloat();
        const rapidjson::Value& specular = object["specular"];
        gameAsset.specular.x = specular[0].GetFloat();
        gameAsset.specular.y = specular[1].GetFloat();
        gameAsset.specular.z = specular[2].GetFloat();
        gameAsset.linear = object["linear"].GetFloat();
        gameAsset.quadratic = object["quadratic"].GetFloat();
        gameAsset.constant = object["constant"].GetFloat();
        gameAsset.cutOff = object["cutoff"].GetFloat();
        gameAsset.outerCutOff = object["outerCutOff"].GetFloat();

        lights.insert(gameAsset);
    }
    return lights;
}

void ResourceManager::createBatches() {
    Display.getBatchRenderer().createBatch(std::string("dynamicObjects"), Display.getModelShader());
    Display.getBatchRenderer().createBatch(std::string("staticObjects"), Display.getModelShader());
    Display.getBatchRenderer().createBatch(std::string("enemyObjects"), Display.getModelShader());
    Display.getBatchRenderer().createBatch(std::string("lights"), Display.getLightShader());
}

// PhysicsManager should be responsible for lifetime management of these pointers
void ResourceManager::buildObjects() {
    Display.getBatchRenderer().addGlobalUniforms(
        "dynamicObjects", std::make_pair(std::string("view"), glm::mat4(1.0f)),
        std::make_pair(std::string("projection"), glm::mat4(1.0f)));

    Display.getBatchRenderer().addGlobalUniforms(
        "staticObjects", std::make_pair(std::string("view"), glm::mat4(1.0f)),
        std::make_pair(std::string("projection"), glm::mat4(1.0f)));

    for (const auto& object : ObjectRegistry) {
        Model* model = nullptr;
        std::unique_ptr<DynamicObject> dynInst = nullptr;
        std::unique_ptr<StaticObject> staticInst = nullptr;

        if (object.filepath.compare("null") != 0) {
            model = new Model(object.filepath);

            switch (object.staticFlag) {
                case 0: {
                    dynInst = std::make_unique<DynamicObject>(object.UID, model, object.position,
                                                              object.boundingVolume);
                    Physics.addDynamicObject(dynInst);
                    // Remember to delete objectInst when done
                    break;
                }
                case 1: {
                    staticInst = std::make_unique<StaticObject>(object.UID, model, object.position,
                                                                object.boundingVolume);
                    Physics.addStaticObject(staticInst);
                    // Remember to delete objectInst when done
                    break;
                }
                default:
                    std::cout << "check static flag for object " << object.UID << std::endl;
                    break;
            }

            Display.getBatchRenderer().addModelToBatch(
                dynInst == nullptr ? "staticObjects" : "dynamicObjects",
                dynInst == nullptr ? static_cast<PhysicsObject*>(staticInst.get())
                                   : static_cast<PhysicsObject*>(dynInst.get()));
        }
    }
}

void ResourceManager::buildProjectiles() {
    for (const auto& projectile : ProjectileRegistry) {
        Projectiles.addProjectileAsset(projectile);
    }
}

void ResourceManager::buildEnemies() {
    Display.getBatchRenderer().addGlobalUniforms(
        "enemyObjects", std::make_pair(std::string("view"), glm::mat4(1.0f)),
        std::make_pair(std::string("projection"), glm::mat4(1.0f)));

    for (const auto& enemyAsset : EnemyRegistry) {
        Model* newModel = new Model(enemyAsset.filepath);

        std::unique_ptr<Enemy> newEnemy = nullptr;

        newEnemy = std::make_unique<Enemy>(enemyAsset.UID, enemyAsset.position, newModel,
                                           enemyAsset.boundingVolume, enemyAsset.health,
                                           enemyAsset.inverseMass);

        Enemies.addEnemy(newEnemy);

        Display.getBatchRenderer().addModelToBatch("enemyObjects",
                                                   static_cast<PhysicsObject*>(newEnemy.get()));
    }
}

void ResourceManager::buildLightSources() {
    //   Display.getBatchRenderer().addGlobalUniforms(
    //     "lights",
    //     std::make_pair(std::string("view"), Camera.getViewMatrix()),
    //     std::make_pair(std::string("projection"), Display.getPerspectiveMatrix())
    //   );

    // for (const auto& light : LightSourceRegistry) {

    //   LightSource* lightInst = new LightSource(light.UID, model, light.type, light.position,
    //   light.direction, light.ambient, light.diffuse, light.specular, light.constant,
    //   light.linear,
    //                     light.quadratic, light.cutOff, light.outerCutOff);
    //   Light.addLightSource(lightInst);
    // }
}

// void ResourceManager::buildEnvironmentRegistry(EnvironmentManager& m_EnvironmentManager) {
//   for (auto i = EnvironmentRegistry.begin(); i != EnvironmentRegistry.end(); i++) {
//       if (i->type.compare("Terrain") == 0) {
//         Terrain groundPlane(i->texturePath.c_str(), i->size, i->xOffset, i->yOffset, i->zOffset);
//         m_EnvironmentManager.addObject(groundPlane);
//     }
//   }
// }

void ResourceManager::setCameraValues() {
    const rapidjson::Value& valueArray = this->camera;

    for (rapidjson::SizeType i = 0; i < valueArray.Size(); i++) {
        const rapidjson::Value& object = valueArray[i];
        if (!object.IsObject()) {
            std::cerr << "Error: Expected object in JSON array!" << std::endl;
            continue;
        }

        Camera.setMaxYawRate(object["maxYaw"].GetFloat());
        Camera.setMaxPitchRate(object["maxPitch"].GetFloat());
        const rapidjson::Value& cameraPosition = object["cameraPosition"];
        Camera.setCameraPOS(cameraPosition[0].GetFloat(), cameraPosition[1].GetFloat(),
                            cameraPosition[2].GetFloat());
        Camera.setCameraSpeed(object["cameraSpeed"].GetFloat());
    }
}

void ResourceManager::getAssetRegistryInfo() {
    std::cout << "Asset registry info: " << std::endl;
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << i->UID << " " << i->filepath << std::endl;
    }
    for (auto i = ProjectileRegistry.begin(); i != ProjectileRegistry.end(); i++) {
        std::cout << i->UID << std::endl;
    }
    for (auto i = LightSourceRegistry.begin(); i != LightSourceRegistry.end(); i++) {
        std::cout << i->UID << " " << i->filepath << std::endl;
    }
}

CollisionType ResourceManager::getShapeTypeFromJSON(const rapidjson::Value& doc) {
    if (doc.HasMember("boundingVolume") && doc["boundingVolume"].IsString()) {
        std::string typeStr = doc["boundingVolume"].GetString();

        if (typeStr == "ConvexHull") return ColliderFactory::fromString("ConvexHull");
        if (typeStr == "Plane") return ColliderFactory::fromString("Plane");
        if (typeStr == "OBB") return ColliderFactory::fromString("OBB");
        if (typeStr == "Sphere") return ColliderFactory::fromString("Sphere");

        throw std::runtime_error("Invalid shape type: " + typeStr);
    }
    throw std::runtime_error("Missing or invalid 'type' field in JSON");
}
