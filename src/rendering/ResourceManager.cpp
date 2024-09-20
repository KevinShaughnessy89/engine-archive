#include "ResourceManager.hpp"
#include "physics/PhysicsObject.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/LightManager.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "physics/Projectile.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/StaticObject.hpp"
#include "rendering/LightSource.hpp"
#include "rendering/CameraManager.hpp"
#include "core/Core.hpp"
#include "rendering/Model.hpp"
#include "core/Config.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/DisplayManager.hpp"

ResourceManager::ResourceManager() {
  loadJSONFromFile(Config::ObjectPath, object);
  loadJSONFromFile(Config::ProjectilePath, projectile);
  loadJSONFromFile(Config::LightPath, light);
  loadJSONFromFile(Config::CameraPath, camera);
  // loadJSONFromFile(environmentPath, environment);
  this->ObjectRegistry = parseObjectsFromJSON(object);
  this->ProjectileRegistry = parseProjectilesFromJSON(projectile);
  this->LightSourceRegistry = parseLightSourcesFromJSON(light);
  // this->EnvironmentRegistry = parseEnvironmentFromJSON(environment);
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

std::unordered_set<ObjectAsset> ResourceManager::parseObjectsFromJSON(const rapidjson::Document& doc) {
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
    gameAsset.filePath = object["filePath"].GetString();
    gameAsset.shaderType = object["shaderType"].GetString();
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

std::unordered_set<ProjectileAsset> ResourceManager::parseProjectilesFromJSON(const rapidjson::Document& doc) {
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
    gameAsset.filePath = object["filePath"].GetString();
    gameAsset.shaderType = object["shaderType"].GetString();
    gameAsset.inverseMass = object["inverseMass"].GetFloat();
    gameAsset.force = object["force"].GetFloat();
    gameAsset.staticFlag = object["staticFlag"].GetInt();
    const rapidjson::Value& position = object["position"];
    gameAsset.position.x = position[0].GetFloat();
    gameAsset.position.y = position[1].GetFloat();
    gameAsset.position.z = position[2].GetFloat();
    projectiles.insert(gameAsset);
  }
  return projectiles;
}

std::unordered_set<EnvironmentAsset> ResourceManager::parseEnvironmentFromJSON(const rapidjson::Document& doc) {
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
  gameAsset.shaderType = object["shaderType"].GetString();
  gameAsset.size = object["size"].GetFloat();
  gameAsset.xOffset = object["xOffset"].GetFloat();
  gameAsset.yOffset = object["yOffset"].GetFloat();
  gameAsset.zOffset = object["zOffset"].GetFloat();
  environment.insert(gameAsset);
  }
  return environment;
}

std::unordered_set<LightAsset> ResourceManager::parseLightSourcesFromJSON(const rapidjson::Document& doc) {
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
    gameAsset.filePath = object["filePath"].GetString();
    gameAsset.shaderType = object["shaderType"].GetString();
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
    gameAsset.constant = object["constant"].GetFloat();
    gameAsset.linear = object["linear"].GetFloat();
    gameAsset.quadratic = object["quadratic"].GetFloat();
    gameAsset.constant = object["constant"].GetFloat();
    gameAsset.cutOff = object["cutoff"].GetFloat();
    gameAsset.outerCutOff = object["outerCutOff"].GetFloat();
    gameAsset.filePath = object["filePath"].GetString();
    
    lights.insert(gameAsset);
  }
  return lights;
}

void ResourceManager::createBatches() {
  Display.getBatchRenderer()->createBatch(std::string("dynamicObjects"), Display.getShader("model"));
  Display.getBatchRenderer()->createBatch(std::string("staticObjects"), Display.getShader("model"));
  Display.getBatchRenderer()->createBatch(std::string("lights"), Display.getShader("light"));
  Display.getBatchRenderer()->createBatch(std::string("projectiles"), Display.getShader("model"));

}

// PhysicsManager should be responsible for lifetime management of these pointers
void ResourceManager::buildObjects() {


    for (const auto& object : ObjectRegistry) {    
      
      Model* model = nullptr;

      if (object.filePath.compare("null") != 0) {
          model = new Model(object.filePath, object.shaderType);
          Display.getBatchRenderer()->addGlobalUniforms(
          "dynamicObjects",
          std::make_pair(std::string("view"), Camera.getViewMatrix()),
          std::make_pair(std::string("viewPos"), Camera.getCameraForward()),
          std::make_pair(std::string("perspective"), Display.getPerspectiveMatrix())
        );
          Display.getBatchRenderer()->addModelUniforms(
            "objects",
            model,
            std::make_pair(std::string("model"), model->modelMatrix),
            std::make_pair(std::string("inverseTranspose"), model->inverseTranspose)
            );
      }
      switch (object.staticFlag) {
          case 0: {
              DynamicObject* objectInst = new DynamicObject(object.UID, model, object.position, object.boundingVolume);
              Physics.addDynamicObject(objectInst);
              // Remember to delete objectInst when done
              break;
          }
          case 1: {
              StaticObject* objectInst = new StaticObject(object.UID, model, object.position, object.boundingVolume);
              Physics.addStaticObject(objectInst);
              // Remember to delete objectInst when done
              break;
          }
          default:
              std::cout << "check static flag for object " << object.UID << std::endl;
              break;
      }
    }
}


void ResourceManager::buildProjectiles() {

        Display.getBatchRenderer()->addGlobalUniforms(
        "projectiles",
        std::make_pair(std::string("view"), Camera.getViewMatrix()),
        std::make_pair(std::string("viewPos"), Camera.getCameraForward()),
        std::make_pair(std::string("perspective"), Display.getPerspectiveMatrix())
        );

        for (const auto& projectile : ProjectileRegistry) {
        Model* model = nullptr;

        if (projectile.filePath.compare("null") != 0) {
            model = new Model(projectile.filePath, projectile.shaderType);
            Display.getBatchRenderer()->addModelUniforms(
            "projectiles",
            model,
            std::make_pair(std::string("model"), model->modelMatrix),
            std::make_pair(std::string("inverseTranspose"), model->inverseTranspose)
          );
        }
        
        Projectile projectileInst(projectile.UID, model, projectile.position, projectile.staticFlag, projectile.inverseMass, projectile.force);
        Projectiles.addProjectile(projectileInst);
    }
} 

void ResourceManager::buildLightSources() {

    Display.getBatchRenderer()->addGlobalUniforms(
      "lights",
      std::make_pair(std::string("view"), Camera.getViewMatrix()),
      std::make_pair(std::string("perspective"), Display.getPerspectiveMatrix())
    );
  for (const auto& light : LightSourceRegistry) {
    Model* model = nullptr;

    if (light.filePath.compare("null") != 0) {
        model = new Model(light.filePath, light.shaderType);
        Display.getBatchRenderer()->addModelUniforms(
            std::string("lights"),
            model,
            std::make_pair(std::string("model"), model->modelMatrix),
            std::make_pair(std::string("inverseTranspose"), model->inverseTranspose)
        );
    }

    LightSource* lightInst = new LightSource(light.UID, model, light.type, light.position, light.direction, light.ambient, light.diffuse, light.specular, light.constant, light.linear,
                      light.quadratic, light.cutOff, light.outerCutOff);
    Light.addLightSource(lightInst);
  }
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
  const rapidjson::Value& valueArray = camera;

  for (rapidjson::SizeType i = 0; i < valueArray.Size(); i++) {
    const rapidjson::Value& object = valueArray[i];
    if (!object.IsObject()) {
      std::cerr << "Error: Expected object in JSON array!" << std::endl;
      continue;
    }

    Camera.setMaxYawRate(object["maxYaw"].GetFloat());
    Camera.setMaxPitchRate(object["maxPitch"].GetFloat());
    const rapidjson::Value& cameraPosition = object["cameraPosition"];
    Camera.setCameraPOS(cameraPosition[0].GetFloat(), cameraPosition[1].GetFloat(), cameraPosition[2].GetFloat());
    Camera.setCameraSpeed(object["cameraSpeed"].GetFloat());
  }
}


void ResourceManager::getAssetRegistryInfo() {
  std::cout << "Asset registry info: " << std::endl;
  for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
      std::cout << i->UID << " " << i->filePath << std::endl;
  }
  for (auto i = ProjectileRegistry.begin(); i != ProjectileRegistry.end(); i++) {
      std::cout << i->UID << " " << i->filePath << std::endl;
  }
  for (auto i = LightSourceRegistry.begin(); i != LightSourceRegistry.end(); i++) {
      std::cout << i->UID << " " << i->filePath << std::endl;
  }
}

CollisionType ResourceManager::getShapeTypeFromJSON(const rapidjson::Value& doc) {
    if (doc.HasMember("boundingVolume") && doc["boundingVolume"].IsString()) {
        std::string typeStr = doc["boundingVolume"].GetString();
        
        if (typeStr == "ConvexHull") return CollisionShape::createType("ConvexHull");
        if (typeStr == "Plane") return CollisionShape::createType("Plane");
        if (typeStr == "OBB") return CollisionShape::createType("OBB");
              
        throw std::runtime_error("Invalid shape type: " + typeStr);
    }
    throw std::runtime_error("Missing or invalid 'type' field in JSON");
}