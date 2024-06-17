#include "ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"


ResourceManager::ResourceManager(std::string assetsFilePath) {
    buildAssetRegistry(assetsFilePath);
}

Asset ResourceManager::addAsset(std::string assetFileLine) {
    Asset asset;
    std::string token;
    std::stringstream assetStream(assetFileLine);
    int paramNum = 0; // currently there are three parameters that need to be read from assets.txt
    while (std::getline(assetStream, token, ' ') && paramNum < 7) {
            // std::cout << token << std::endl << paramNum << std::endl;
            if (paramNum == 0)
                asset.UID = token;
            if (paramNum == 1)
                asset.filePath = token;
            if (paramNum == 2)
                asset.assetType = token;
            if (paramNum == 3) {
                if (token.compare("static") == 0) {
                    asset.staticFlag = 1;
                } else if (token.compare("dynamic") == 0) {
                    asset.staticFlag = 0;
                } else std::cerr << "Error, bad static flag" << std::endl;
            }
            if (paramNum == 4)
                asset.xInitial = std::stof(token);
            if (paramNum == 5)
                asset.yInitial = std::stof(token);
            if (paramNum == 6)
                asset.zInitial = std::stof(token);
            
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


void ResourceManager::buildPhysicsManagerObjects(PhysicsManager* _PhysicsManager) {
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        if (i->assetType == "object") {
            Object object(i->UID, i->filePath, i->staticFlag, i->xInitial, i->yInitial, i->zInitial);
            _PhysicsManager->addObject(object);
        }
    }
}

void ResourceManager::buildProjectiles(ProjectileManager* _ProjectileManager) {
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        if (i->assetType == "projectile") {
            Projectile projectile(i->UID, i->filePath, 1.0f, 100.0f);
            _ProjectileManager->popProjectiles(projectile);
        }
    }
}

void ResourceManager::buildLightSources(LightManager* _LightManager) {
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        if (i->assetType.compare("directionalLight") == 0) {
            LightSource light(i->UID, i->filePath, i->staticFlag, i->xInitial, i->yInitial, i->zInitial);
            _LightManager->addDirectionalLight(light);
        }
        if (i->assetType.compare("pointLight") == 0) {
            LightSource light(i->UID, i->filePath, i->staticFlag, i->xInitial, i->yInitial, i->zInitial);
            _LightManager->addPointLight(light);
        }
        if (i->assetType.compare("spotLight") == 0) {
            LightSource light(i->UID, i->filePath, i->staticFlag, i->xInitial, i->yInitial, i->zInitial);
            _LightManager->addSpotLight(light);
        }
    }
}

void ResourceManager::getAssetRegistryInfo() {
    int count = 0;
    for (auto i = assetRegistry.begin(); i != assetRegistry.end(); i++) {
        std::cout << "Asset number " << count << ": " << i->UID << " " << i->assetType << std::endl << " " << i->filePath;
        count++;
    }
}