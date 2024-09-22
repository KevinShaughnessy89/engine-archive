#pragma once

#include "core/PrecompiledHeader.hpp"

class ShaderProgram;

struct TextureData {
    std::string name;
    int width;
    int height;
    int nrChannels;
    unsigned char* data;
    TextureData() = default;
    TextureData(const std::string& texturePath, const std::string& name) {
        getTextureData(texturePath);
    }
    void getTextureData(const std::string& texturePath) {
        data = stbi_load(texturePath.c_str(), &width, &height, &nrChannels, 0);
        if (!data) {
            std::cout << "Texture data failed to load at path: " << texturePath << std::endl;
        }
    }
};

class Texture {
    public:
        Texture() {}
        Texture(const std::string& name, const std::string& type,
                const std::string& uniform = "");
        GLuint textureID;
        std::string name;
        std::string type;
        std::string uniform;
        virtual void loadTexture(std::vector<TextureData>& textureData) = 0;
        virtual void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) = 0;
        virtual void setUniform(std::string uniform);
        
};

class Texture2D : public Texture {
    public:
        Texture2D(std::vector<TextureData>& textureData, const std::string& name, const std::string& type, const std::string& uniform = "");
        void loadTexture(std::vector<TextureData>& textureData) override;
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) override;
};

class TextureCube : public Texture {
    public:
        TextureCube(std::vector<TextureData>& textureData, const std::string& name, const std::string& type,
                    const std::string& uniform = "");
        void loadTexture(std::vector<TextureData>& textureData) override;
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) override;
};