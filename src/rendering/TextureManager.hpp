#pragma once

#include "rendering/Texture.hpp"

class Texture;

class TextureManager {
    public:
        void init();
        void addDirectory(std::string directory) { directories.push_back(directory); }
        void loadTextureDataFromDirectories();
        void loadTextures(std::unordered_map<std::string, TextureData>& textureData);
        void saveTextureData(TextureData& data, const std::string& filename);
        void loadTextureData(TextureData& data, const std::string& filename);
        Texture* getTexture(const std::string& name);
        Texture* getTextureAs(const std::string currentName, const std::string newName);
        void setUniform(const std::string& name, std::string uniform);
        void addTexture(const std::string& name, Texture* texture) { textures[name] = texture; }
    
    private:
        std::vector<std::string> directories;
        std::unordered_map<std::string, Texture*> textures;
};