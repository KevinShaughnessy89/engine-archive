#ifndef _RESOURCEMANAGER
#define _RESOURCEMANAGER

#include <unordered_set>
#include <functional>
#include <cstring>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>
#include <memory>
#include "Model.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/physics/World.h"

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
        void buildWorldObjects(World* _WorldManager);
        void getAssetRegistryInfo();

    private:
        std::unordered_set<Asset> assetRegistry;
};

#endif