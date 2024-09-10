#pragma once

class Texture;

class TextureManager {
    public:
        void init();
        std::vector<Texture*> loadTexturesFromDirectory(const std::string& directory);
        Texture* getTexture(const std::string& name);
        std::vector<Texture*> getTerrainTextures();
        std::unordered_map<std::string, Texture*> textures;
        void setUniform(const std::string& name, std::string uniform);
};