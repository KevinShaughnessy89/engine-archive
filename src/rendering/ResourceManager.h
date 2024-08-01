#ifndef _RESOURCEMANAGER
#define _RESOURCEMANAGER

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/Config.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class EnvironmentManager;
class Model;
class PhysicsObject;
class Camera;
class PhysicsManager;
class LightSource;
class LightManager;
class Projectile;
class ProjectileManager;

struct ObjectAsset {
    std::string UID;
    std::string filePath;
    float inverseMass;
    float initialAcceleration;
    int staticFlag;
    glm::vec4 position;
    Shape::Type boundingVolume;

    ObjectAsset() {
        UID, filePath = "";
    }

    bool operator==(const ObjectAsset& T) const {
        return (
            this->UID == T.UID &&
            this->filePath == T.filePath
        ); 
    }

    size_t operator()(const ObjectAsset& T) const {
        return std::hash<std::string>()(T.UID);
    }
};

struct EnvironmentAsset {
    std::string UID;
    std::string boundingVolume;
    std::string texturePath;
    std::string type;
    float size;
    float xOffset;
    float yOffset;
    float zOffset;

    EnvironmentAsset() {
        UID, boundingVolume = "";
    }
    bool operator==(const EnvironmentAsset& T) const {
        return (
            this->UID == T.UID &&
            this->boundingVolume == T.boundingVolume
        ); 
    }

    size_t operator()(const EnvironmentAsset& T) const {
        return std::hash<std::string>()(T.UID);
    }
};

struct ProjectileAsset {
    std::string UID;
    std::string filePath;
    float inverseMass;
    float force;
    int staticFlag;
    glm::vec4 position;

    ProjectileAsset() {
        UID, filePath = "";
    }

    bool operator==(const ProjectileAsset& T) const {
        return (
            this->UID == T.UID &&
            this->filePath == T.filePath
        ); 
    }

    size_t operator()(const ProjectileAsset& T) const {
        return std::hash<std::string>()(T.UID);
    }
};  

struct LightAsset {
    std::string UID;
    std::string filePath;
    float inverseMass;
    float initialAcceleration;
    int staticFlag;
    glm::vec4 position;
    int type;
    glm::vec4 direction;
    glm::vec4 ambient;
    glm::vec4 diffuse;
    glm::vec4 specular;
    float constant;
    float linear;
    float quadratic;
    float shininness;
    float cutOff;
    float outerCutOff;  
    
    LightAsset() {
        UID, filePath = "";
    }

    bool operator==(const LightAsset& T) const {
        return (
            this->UID == T.UID &&
            this->filePath == T.filePath
        ); 
    }

    size_t operator()(const LightAsset& T) const {
        return std::hash<std::string>()(T.UID);
    }
};

namespace std {
    template<> struct hash<ObjectAsset> {
        std::size_t operator()(const ObjectAsset& asset) const noexcept {
            return asset(asset);
        }
    };
}

namespace std {
    template<> struct hash<ProjectileAsset> {
        std::size_t operator()(const ProjectileAsset& asset) const noexcept {
            return asset(asset);
        }
    };
}

namespace std {
    template<> struct hash<LightAsset> {
        std::size_t operator()(const LightAsset& asset) const noexcept {
            return asset(asset);
        }
    };
}

namespace std {
    template<> struct hash<EnvironmentAsset> {
        std::size_t operator()(const EnvironmentAsset& asset) const noexcept {
            return asset(asset);
        }
    };
}

class ResourceManager {

    public:
        ResourceManager(std::string objectPath, std::string projectilePath, std::string lightPath, 
                        std::string cameraPath, std::string environmentPath);
        void buildAssetRegistry(std::string assetsFilePath);
        void buildObjects(PhysicsManager& PhysicsManager);
        void buildProjectiles(ProjectileManager& ProjectileManager);
        void buildLightSources(LightManager& LightManager);
        // void buildEnvironmentRegistry(EnvironmentManager& m_EnvironmentManager);
        void setCameraValues(Camera& CameraManager);
        void getAssetRegistryInfo();

        bool loadJSONFromFile(const std::string& filename, rapidjson::Document& doc);
        std::unordered_set<ObjectAsset> parseObjectsFromJSON(const rapidjson::Document& doc);
        std::unordered_set<ProjectileAsset> parseProjectilesFromJSON(const rapidjson::Document& doc);
        std::unordered_set<LightAsset> parseLightSourcesFromJSON(const rapidjson::Document& doc);
        std::unordered_set<EnvironmentAsset> parseEnvironmentFromJSON(const rapidjson::Document& doc);
        Shape::Type getShapeTypeFromJSON(const rapidjson::Value& doc);
   
    private:
        rapidjson::Document object;
        rapidjson::Document projectile;
        rapidjson::Document light;
        rapidjson::Document camera;
        rapidjson::Document environment;
        std::unordered_set<ObjectAsset> ObjectRegistry;
        std::unordered_set<ProjectileAsset> ProjectileRegistry;
        std::unordered_set<LightAsset> LightSourceRegistry;
        // std::unordered_set<EnvironmentAsset> EnvironmentRegistry;
};

#endif