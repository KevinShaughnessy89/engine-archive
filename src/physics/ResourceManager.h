#ifndef _RESOURCEMANAGER
#define _RESOURCEMANAGER

#include <unordered_set>
#include <functional>
#include <cstring>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>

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
        size_t operator()(const Asset& asset) const noexcept {
            asset(asset);
        }
    };
}

class ResourceManager {

    public:
        ResourceManager(std::string assetListFilePath);
        void buildAssetList(std::string assetListFilePath);
        Asset addAssetToList(std::string assetListFileLine);
        void getAssetRegistryInfo();

        // TODO - load asset list, then choose the necessary models for the current scene.
        // Then load them up and render. modelRegistry will keep pointers to all models that 
        // need to be rendered at that moment.

    private:
        std::unordered_set<Asset> assetList;
        std::vector<Model*> modelRegistry;
};

#endif