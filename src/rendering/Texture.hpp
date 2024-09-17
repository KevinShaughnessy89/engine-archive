#pragma once

#include "core/PrecompiledHeader.hpp"

class ShaderProgram;

class Texture {
    public:
        Texture();
        GLuint textureID;
        std::string name;
        std::string type;
        std::string path;
        std::string uniform;
        int width;
        int height;
        int nrChannels;
        unsigned char* data;
        void loadTexture2D(const char* texturePath, std::string uniform = "");
        void loadTextureCube(std::vector<std::string> textures, std::string uniform);
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0);
        void setUniform(std::string uniform);
};
