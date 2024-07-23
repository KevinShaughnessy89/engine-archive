#include "ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/Projectile.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightSource.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "Model.h"

ResourceManager::ResourceManager(std::string objectPath, std::string projectilePath, std::string lightPath,
                                 std::string cameraPath, std::string environmentPath) {
  loadJSONFromFile(objectPath, object);
  loadJSONFromFile(projectilePath, projectile);
  loadJSONFromFile(lightPath, light);
  loadJSONFromFile(cameraPath, camera);
  loadJSONFromFile(environmentPath, environment);
  this->ObjectRegistry = parseObjectsFromJSON(object);
  this->ProjectileRegistry = parseProjectilesFromJSON(projectile);
  this->LightSourceRegistry = parseLightSourcesFromJSON(light);
  this->EnvironmentRegistry = parseEnvironmentFromJSON(environment);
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
  std::cout << "parseEnvironmentFromJSON" << std::endl;
  for (rapidjson::SizeType i = 0; i < environmentArray.Size(); i++) {
    const rapidjson::Value& object = environmentArray[i];
    if (!object.IsObject()) {
      std::cerr << "Error: Expected object in JSON array!" << std::endl;
      continue;
  }

  EnvironmentAsset environmentAsset;
  environmentAsset.UID = object["UID"].GetString();
  environmentAsset.boundingVolume = object["boundingVolume"].GetString();
  environmentAsset.texturePath = object["texturePath"].GetString();
  environmentAsset.type = object["type"].GetString();
  environmentAsset.size = object["size"].GetFloat();
  environmentAsset.xOffset = object["xOffset"].GetFloat();
  environmentAsset.yOffset = object["yOffset"].GetFloat();
  environmentAsset.zOffset = object["zOffset"].GetFloat();
  environment.insert(environmentAsset);
  std::cout << "environment asset created with UID " << environmentAsset.UID << std::endl;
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

// PhysicsManager should be responsible for lifetime management of these pointers
void ResourceManager::buildObjects(PhysicsManager& PhysicsManager) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (i->staticFlag == 0) {
          DynamicObject* object = new DynamicObject(i->UID, i->filePath, i->position, i->boundingVolume);
          PhysicsManager.addDynamicObject(object);
        } else if (i->staticFlag == 1) {
          StaticObject* object = new StaticObject(i->UID, i->filePath, i->position, i->boundingVolume);
          PhysicsManager.addStaticObject(object);
        } else std::cout << "check static flag for object " << i->UID << std::endl;
    }
}


void ResourceManager::buildProjectiles(ProjectileManager& ProjectileManager) {
    for (auto i = ProjectileRegistry.begin(); i != ProjectileRegistry.end(); i++) {
            Projectile projectile(i->UID, i->filePath, i->position, i->staticFlag, i->inverseMass, i->force);
            ProjectileManager.addProjectile(projectile);
    }
} 

void ResourceManager::buildLightSources(LightManager& LightManager) {
  for (auto i = LightSourceRegistry.begin(); i != LightSourceRegistry.end(); i++) {
    LightSource* light = new LightSource(i->UID, i->filePath, i->type, i->position, i->direction, i->ambient, i->diffuse, i->specular, i->constant, i->linear,
                      i->quadratic, i->cutOff, i->outerCutOff);
    LightManager.addLightSource(light);
  }
  getAssetRegistryInfo();
}

void ResourceManager::buildEnvironmentRegistry(EnvironmentManager& m_EnvironmentManager) {
  for (auto i = EnvironmentRegistry.begin(); i != EnvironmentRegistry.end(); i++) {
    std::cout << "asset type: " << i->type << std::endl;
      if (i->type.compare("GroundPlane") == 0) {
        GroundPlane groundPlane(i->texturePath.c_str(), i->size, i->xOffset, i->yOffset, i->zOffset);
        m_EnvironmentManager.addObject(groundPlane);
        std::cout << "In resourceManager just built " << i->zOffset << std::endl;
    }
  }
}

void ResourceManager::setCameraValues(Camera& CameraManager) {
  const rapidjson::Value& valueArray = camera;

  for (rapidjson::SizeType i = 0; i < valueArray.Size(); i++) {
    const rapidjson::Value& object = valueArray[i];
    if (!object.IsObject()) {
      std::cerr << "Error: Expected object in JSON array!" << std::endl;
      continue;
    }

    CameraManager.setMaxYawRate(object["maxYaw"].GetFloat());
    CameraManager.setMaxPitchRate(object["maxPitch"].GetFloat());
    const rapidjson::Value& cameraPOS = object["cameraPOS"];
    CameraManager.setCameraPOS(cameraPOS[0].GetFloat(), cameraPOS[1].GetFloat(), cameraPOS[2].GetFloat());
    CameraManager.setCameraSpeed(object["cameraSpeed"].GetFloat());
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

Shape::Type ResourceManager::getShapeTypeFromJSON(const rapidjson::Value& doc) {
    if (doc.HasMember("boundingVolume") && doc["boundingVolume"].IsString()) {
        std::string typeStr = doc["boundingVolume"].GetString();
        
        if (typeStr == "ConvexHull") return Shape::Type::ConvexHull;
        if (typeStr == "Plane") return Shape::Type::Plane;
        if (typeStr == "OBB") return Shape::Type::OBB;
              
        throw std::runtime_error("Invalid shape type: " + typeStr);
    }
    throw std::runtime_error("Missing or invalid 'type' field in JSON");
}