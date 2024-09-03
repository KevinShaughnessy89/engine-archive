#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Texture {
    public:
        GLuint textureID;
        std::string type;
        std::string path;
        int width;
        int height;
        int nrChannels;
        char* data;
        static unsigned int specularNr = 1;
        static unsigned int normalNr   = 1;
        static unsigned int heightNr   = 1;
        static unsigned int diffuseNr  = 1;
        void loadTexture(const char* texturePath);
        void bindTexture(ShaderProgram* shader, std::string uniform, unsigned int textureUnit = 0);
}