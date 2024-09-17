#include "TextureManager.hpp"
#include "rendering/AssetFilePath.hpp"
#include <filesystem>
#include "Texture.hpp"

void TextureManager::init() {

}

std::vector<Texture*> TextureManager::loadTexturesFromDirectory(const std::string& directory) {
    std::vector<Texture*> loadedTextures;

    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file()) {
            std::string extension = entry.path().extension().string();
            if (extension == ".jpg" || extension == ".png" || extension == ".tga") {
                std::string filename = entry.path().stem().string();
                std::string fullPath = entry.path().string();

                // Check if texture is already loaded
                if (textures.find(filename) == textures.end()) {
                    Texture* texture = new Texture;
                    texture->loadTexture2D(fullPath.c_str());
                    texture->name = filename;
                    textures[filename] = texture;
                    loadedTextures.push_back(texture);
                    std::cout << "Loaded texture: " << filename << std::endl;
                } else {
                    loadedTextures.push_back(textures[filename]);
                    std::cout << "Using existing texture: " << filename << std::endl;
                }
            }
        }
    }

    return loadedTextures;
}

Texture* TextureManager::getTexture(const std::string& name) {
    auto it = textures.find(name);
    if (it != textures.end()) {
        return it->second;
    }
    return nullptr;
}

void TextureManager::setUniform(const std::string& name, std::string uniform) {
    Texture* texture = getTexture(name);
    texture->setUniform(uniform);
}