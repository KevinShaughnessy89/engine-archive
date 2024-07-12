#include "EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

void EnvironmentManager::addObject(GroundPlane groundPlane) {
    EnvironmentRegistry.push_back(groundPlane);
    std::cout << "pushed back ground plane " << groundPlane.texturePath << std::endl;
}

void EnvironmentManager::initGroundPlane() {
    std::cout << "in initGroundPlane" << std::endl;
    for (auto& asset : EnvironmentRegistry) {
        std::cout << "asset: " << asset.texturePath << std::endl;
        if (asset.type == AssetType::GroundPlane) {
            bool value = asset.type == AssetType::GroundPlane;
            std::cout << value << std::endl;
            asset.init();
            std::cout << "ran init" << std::endl;
        }
    }
}

void EnvironmentManager::draw(ShaderProgram* shader) {
    for (auto asset : EnvironmentRegistry) {
        asset.draw(shader);
    }
}