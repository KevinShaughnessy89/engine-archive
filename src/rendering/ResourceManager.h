#ifndef _RESOURCEMANAGER
#define _RESOURCEMANAGER

#include <unordered_set>
#include <functional>
#include <cstring>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include "Model.h"

struct Asset {
    std::string UID;
    std::string assetType;
    std::string filePath;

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
        void buildModelLibrary();
        void getAssetRegistryInfo();
        void drawModelLibrary(ShaderProgram* shader);

    private:
        std::unordered_set<Asset> assetRegistry;
        std::vector<Model*> modelLibrary;
};

#endif