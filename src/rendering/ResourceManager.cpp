#include "ResourceManager.h"

ResourceManager::ResourceManager(std::string assetsFilePath) {
    buildAssetRegistry(assetsFilePath);
}

Asset ResourceManager::addAsset(std::string assetFileLine) {
    Asset asset;
    std::string token;
    std::stringstream assetStream(assetFileLine);
    int paramNum = 0; // currently there are three parameters that need to be read from assets.txt
    while (std::getline(assetStream, token, ' ') && paramNum < 3) {
            // std::cout << token << std::endl << paramNum << std::endl;
            if (paramNum == 0)
                asset.UID = token;
            if (paramNum == 1)
                asset.filePath = token;
            if (paramNum == 2)
                asset.assetType = token;
            
            paramNum++;
        }
    
    return asset;
}

void ResourceManager::buildAssetRegistry(std::string assetsFilePath) {
    std::string line;
    std::ifstream assetFile;
    
    assetFile.exceptions(std::ifstream::badbit); 
    assetFile.open(assetsFilePath);
    
    while(std::getline(assetFile, line, '\n')) {
        assetRegistry.insert( addAsset(line) );
    }
}

void ResourceManager::getAssetRegistryInfo() {
    int count = 0;
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        std::cout << "Asset number " << count << ": " << i->UID << " " << i->assetType << std::endl << " " << i->filePath;
        count++;
    }
}

void ResourceManager::buildModelLibrary() {
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        if (i->assetType == "model") {
            Model *newModel = new Model(i->filePath);
            modelLibrary.push_back(newModel);
        }
    }
}

void ResourceManager::drawModelLibrary(ShaderProgram* shader) {
    for (auto i = modelLibrary.begin(); i != modelLibrary.end(); i++) {
        (*i)->Draw(*shader);
    }
}