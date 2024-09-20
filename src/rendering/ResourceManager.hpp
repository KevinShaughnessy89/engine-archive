#pragma once

#include "core/PrecompiledHeader.hpp"

class Model;
class PhysicsObject;
class LightSource;
class Projectile;
enum class CollisionType : int;

struct ObjectAsset {
    std::string UID;
    std::string filePath;
    std::string shaderType;
    float inverseMass;
    float initialAcceleration;
    int staticFlag;
    glm::vec4 position;
    CollisionType boundingVolume;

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
    std::string shaderType;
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
    std::string shaderType;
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
    std::string shaderType;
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
        ResourceManager();
        void buildAssetRegistry();
        void buildObjects();
        void buildProjectiles();
        void buildLightSources();
        void setCameraValues();
        void getAssetRegistryInfo();
        void createBatches();

        bool loadJSONFromFile(const std::string& filename, rapidjson::Document& doc);
        std::unordered_set<ObjectAsset> parseObjectsFromJSON(const rapidjson::Document& doc);
        std::unordered_set<ProjectileAsset> parseProjectilesFromJSON(const rapidjson::Document& doc);
        std::unordered_set<LightAsset> parseLightSourcesFromJSON(const rapidjson::Document& doc);
        std::unordered_set<EnvironmentAsset> parseEnvironmentFromJSON(const rapidjson::Document& doc);
        CollisionType getShapeTypeFromJSON(const rapidjson::Value& doc);
   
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