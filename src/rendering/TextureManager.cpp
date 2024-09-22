#include "TextureManager.hpp"
#include "rendering/AssetFilePath.hpp"
#include <filesystem>
#include "Texture.hpp"

void TextureManager::init() {

}

void TextureManager::loadTextureDataFromDirectories() 
{    
    std::unordered_map<std::string, TextureData> textureData;

    for (const auto& directory : directories) {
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
                    } else {

                        // Check if texture is already loaded
                        if (textureData.find(filename) == textureData.end()) {
                            texData.getTextureData(fullPath);
                            saveTextureData(texData, cacheFilename);
                        } else {
                            return;
                        }
                    }

                    textureData[filename] = texData;
                }
            }
        }
    }
    loadTextures(textureData);
}

void TextureManager::loadTextures(std::unordered_map<std::string, TextureData>& textureData) 
{
    std::vector<TextureData> skyboxTextures;
    std::vector<TextureData> texture2D;
    for (const auto& [name, data] : textureData) {
        if (name.substr(0, 7) == "skybox_") {
            skyboxTextures.push_back(data);
        } else {
            texture2D.push_back(data);
            textures.emplace(name, new Texture2D(texture2D, name, "2D"));
            texture2D.clear();
        }
    }

    textures.emplace("skybox", new TextureCube(skyboxTextures, "skybox", "cube"));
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