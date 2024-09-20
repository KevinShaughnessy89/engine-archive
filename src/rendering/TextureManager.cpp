#include "TextureManager.hpp"
#include "rendering/AssetFilePath.hpp"
#include <filesystem>
#include "Texture.hpp"

void TextureManager::init() {

}

void TextureManager::loadTexturesFromDirectory(const std::string& directory) {
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file()) {
            std::string extension = entry.path().extension().string();
            if (extension == ".jpg" || extension == ".png" || extension == ".tga") {
                std::string filename = entry.path().filename().string();
                std::string fullPath = entry.path().string();
                std::string cacheFilename = std::string(fullPath + ".cache");
                
                TextureData texData(fullPath, fullPath);

                std::ifstream cacheFile(cacheFilename, std::ios::binary);
                if (cacheFile.good()) {
                    loadTextureData(texData, cacheFilename);
                    std::cout << "skipped texture load, already exists" << std::endl;
                } else {

                    // Check if texture is already loaded
                    if (textureData.find(filename) == textureData.end()) {
                        texData.getTextureData(fullPath);
                        saveTextureData(texData, cacheFilename);
                        std::cout << "Loaded texture: " << filename << std::endl;
                    } else {
                        return;
                    }
                }

            textureData[filename] = texData;

            }
        }
    }
}

void TextureManager::saveTextureData(TextureData& data, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    file.write(reinterpret_cast<const char*>(&data.width), sizeof(int));
    file.write(reinterpret_cast<const char*>(&data.height), sizeof(int));
    file.write(reinterpret_cast<const char*>(&data.nrChannels), sizeof(int));
    file.write(reinterpret_cast<const char*>(data.data), data.width * data.height * data.nrChannels);
}

void TextureManager::loadTextureData(TextureData& data, const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    file.read(reinterpret_cast<char*>(&data.width), sizeof(int));
    file.read(reinterpret_cast<char*>(&data.height), sizeof(int));
    file.read(reinterpret_cast<char*>(&data.nrChannels), sizeof(int));
    file.read(reinterpret_cast<char*>(data.data), data.height * data.width * data.nrChannels);
}

void TextureManager::createTexture2D(const std::string& name, const std::string& type, const std::string& uniform) {
    for (const auto& pair : textureData) {
    std::cout << "Key in map: [" << pair.first << "]" << std::endl;
}
    
    auto it = textureData.find(name);
    if (it != textureData.end()) {
        std::vector<TextureData> data;
        data.push_back((*it).second);
        textures.emplace(name, new Texture2D(data, name, "2D", uniform));
    } else {
        std::cout << "Invalid name in createTexture2D: " << name << std::endl;
    }
}

void TextureManager::createTextureCube(const std::string& identifier, const std::vector<std::string>& names, const std::string& uniform) {
    for (const auto& face : names) {
    std::cout << face << std::endl;
}
    std::cout << "size: " << names.size() << std::endl;
    assert(names.size() == 6);
    std::vector<TextureData> data;

    for (const auto& name : names) {
        auto it = textureData.find(name);
        if (it != textureData.end()) {
            data.push_back(it->second);
        } else {
            std::cout << "Invalid name in createTexture2D" << std::endl;
        }
    }
    assert(data.size() == 6);
    textures.emplace(identifier, new TextureCube(data, identifier, "cube", uniform));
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