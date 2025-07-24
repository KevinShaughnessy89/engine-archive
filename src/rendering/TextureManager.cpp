#include "TextureManager.hpp"
#include "rendering/AssetFilePath.hpp"
#include <filesystem>
#include "Texture.hpp"
#include <cassert>

void TextureManager::init() {

}

void TextureManager::loadTextureDataFromDirectories() 
{    
    std::unordered_map<std::string, TextureData> textureData;

    for (const auto& directory : directories) {
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file()) {
                std::string extension = entry.path().extension().string();
                if (extension == ".jpg" || extension == ".png" || extension == ".tga" || extension == ".bmp") {
                    std::string filename = entry.path().filename().string();
                    std::string fullPath = entry.path().string();
                    std::string cacheFilename = std::string(fullPath + ".cache");
                    std::string nameNoExt = entry.path().stem().string();

                    TextureData texData(fullPath, nameNoExt, filename);

                    std::ifstream cacheFile(cacheFilename, std::ios::binary);
                    if (cacheFile.good()) {
                        loadTextureData(texData, cacheFilename);
                    } else {

                        // Check if texture is already loaded
                        if (textureData.find(nameNoExt) == textureData.end()) {
                            texData.getTextureData(fullPath);
                            saveTextureData(texData, cacheFilename);
                        } else {
                            return;
                        }
                    }

                    textureData[nameNoExt] = texData;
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
        } else if (name.substr(0, 7) == "normal_") {
            texture2D.push_back(data);
            textures.emplace(name, new TextureNormalMap(texture2D, name, "normal"));
            texture2D.clear();
        } else if (name.substr(0, 5) == "cube_") {
            skyboxTextures.push_back(data);

        } else {
            texture2D.push_back(data);
            textures.emplace(name, new Texture2D(texture2D, name, "2D"));
            texture2D.clear();
        }
    }
    
    textures.emplace("skyboxTexture", new TextureCube(skyboxTextures, "skyboxTexture", "cube"));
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

Texture* TextureManager::getTextureAs(const std::string currentName, const std::string newName) {

    Texture* tex = getTexture(currentName);
    tex->name = newName;

    return tex;
}

Texture* TextureManager::getTexture(const std::string& name) {
    // trim extension if necessary
    std::string textureName = std::string(name);
    size_t dot = textureName.find_last_of(".");
    if (dot != std::string::npos) {
        textureName = textureName.substr(0, dot);
    }
    auto it = textures.find(textureName);
    if (it != textures.end()) {
        std::cout << "Texture found: " << textureName << std::endl;
        if (it->second) {
            return it->second;
        }
        std::cout << "Warning: texture pointer is null for: " << textureName << std::endl;
        return nullptr;
    } else {
        std::cout << "Warning: texture " << textureName << "not found." << std::endl;

    }
    return nullptr;
}

void TextureManager::setUniform(const std::string& name, std::string uniform) {

    Texture* texture = getTexture(name);

    texture->setUniform(uniform);

    std::cout << "Set uniform for texture: " << name << " to " << uniform << std::endl;
}