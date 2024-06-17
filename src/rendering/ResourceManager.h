#ifndef _RESOURCEMANAGER
#define _RESOURCEMANAGER

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "Model.h"

class Object;
class Camera;
class PhysicsManager;
class ProjectileManager;

struct Asset {
    std::string UID;
    std::string assetType;
    std::string filePath;
    int staticFlag;
    float xInitial;
    float yInitial;
    float zInitial;

    Asset() {
        UID, assetType, filePath = "";
    }

    bool operator==(const Asset& T) const {
        return (
            this->UID == T.UID &&
            this->assetType == T.assetType &&
            this->filePath == T.filePath
        ); 
    }

    size_t operator()(const Asset& T) const {
        return std::hash<std::string>()(T.UID);
    }
};

namespace std {
    template<> struct hash<Asset> {
        std::size_t operator()(const Asset& asset) const noexcept {
            return asset(asset);
        }
    };
}

class ResourceManager {

    public:
        ResourceManager(std::string assetsFilePath);
        void buildAssetRegistry(std::string assetsFilePath);
        Asset addAsset(std::string assetFileLine);
        void buildPhysicsManagerObjects(PhysicsManager* _PhysicsManager);
        void buildProjectiles(ProjectileManager* _ProjectileManager);
        void buildLightSources(LightManager* _LightManager);
        void getAssetRegistryInfo();

    private:
        std::unordered_set<Asset> assetRegistry;
};

#endif