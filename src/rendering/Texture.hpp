#pragma once

#include "core/PrecompiledHeader.hpp"
#include <iostream>
#include <iomanip>

class ShaderProgram;

struct TextureData {
    std::string name;
    std::string filename;
    int width = 0;
    int height = 0;
    int nrChannels = 0;
    unsigned char* data = nullptr;
    bool wasCached = false;

    TextureData() = default;

    TextureData(const std::string& texturePath, const std::string& name, std::string& filename) : name(name), filename(filename) {
        getTextureData(texturePath);
        wasCached = false;
    }

    bool getTextureData(const std::string& texturePath) {
        data = stbi_load(texturePath.c_str(), &width, &height, &nrChannels, 0);
        if (!data) {
            std::cout << "Texture data failed to load at path: " << texturePath << std::endl;
            return false;
        }
        
        return true;
    }

    void printSummary(int maxPixels = 10) const {
        std::cout << "TextureData Summary: \n";
        std::cout << "  Name: " << name << "\n";
        std::cout << "  Dimensions: " << width << "x" << height << "\n";
        std::cout << "  Channels: " << nrChannels << "\n";

        if (!data) {
            std::cout << "  Data pointer is null.\n";
            return;
        }

        int totalPixels = width * height;
        int pixelsToPrint = std::min(maxPixels, totalPixels);

        std::cout << "  First " << pixelsToPrint << " pixels (hex):\n    ";

        // Each pixel has nrChannels bytes (e.g. 3 for RGB, 4 for RGBA)
        for (int i = 0; i < pixelsToPrint; ++i) {
            std::cout << "[";
            for (int c = 0; c < nrChannels; ++c) {
                // Print each channel as 2-digit hex
                unsigned char val = data[i * nrChannels + c];
                std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)val;
                if (c < nrChannels - 1) std::cout << " ";
            }
            std::cout << "] ";
        }
        std::cout << std::dec << "\n"; // reset number base to decimal
    }
};


class Texture {
    public:
        Texture() {}
        Texture(const std::string& name, const std::string& type,
            const std::string& uniform = "");
        Texture(GLuint textureID, const std::string& name, const std::string& type,
            const std::string& uniform = "") : name(name), type(type), uniform(uniform), textureID(textureID) {}
        GLuint textureID;
        std::string name;
        std::string type;
        std::string uniform;
        virtual void loadTexture(std::vector<TextureData*>& textureData) = 0;
        virtual void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) = 0;
        virtual void setUniform(std::string uniform);
        
};

class Texture2D : public Texture {
    public:
        Texture2D(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type, const std::string& uniform = "");
        Texture2D(GLuint textureID, const std::string& name, const std::string& type, const std::string& uniform)
            : Texture(textureID, name, type, uniform) {}
        void loadTexture(std::vector<TextureData*>& textureData) override;
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) override;
};

class TextureCube : public Texture {
    public:
        TextureCube(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type,
                    const std::string& uniform = "");
        void loadTexture(std::vector<TextureData*>& textureData) override;
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) override;
};

class TextureNormalMap : public Texture {
    public:
        TextureNormalMap(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type,
                    const std::string& uniform = "");
        void loadTexture(std::vector<TextureData*>& textureData) override;
        void bindTexture(ShaderProgram* shader, unsigned int textureUnit = 0) override;
};