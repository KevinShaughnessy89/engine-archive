#pragma once

#include "rendering/Texture.hpp"

class Texture;

class TextureManager {
    public:
        void init();
        void loadTexturesFromDirectory(const std::string& directory);
        void saveTextureData(TextureData& data, const std::string& filename);
        void loadTextureData(TextureData& data, const std::string& filename);
        void createTextureCube(const std::string& identifier, const std::vector<std::string>& names, const std::string& uniform = "");
        void createTexture2D(const std::string& name, const std::string& type, const std::string& uniform = "");
        Texture* getTexture(const std::string& name);
        void setUniform(const std::string& name, std::string uniform);
    
    private:
        std::unordered_map<std::string, TextureData> textureData;
        std::unordered_map<std::string, Texture*> textures;
};