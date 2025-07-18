#include "Texture.hpp"
#include "rendering/ShaderProgram.hpp"

Texture::Texture(const std::string& name, const std::string& type,
                 const std::string& uniform)     
    :   name(name), type(type), uniform(uniform) {}


Texture2D::Texture2D(std::vector<TextureData>& textureData, const std::string& name, const std::string& type, const std::string& uniform) 
    :   Texture(name, type, uniform)
{
    loadTexture(textureData);
}

TextureCube::TextureCube(std::vector<TextureData>& textureData, const std::string& name, const std::string& type, const std::string& uniform)
    :   Texture(name, type, uniform) 
{
    loadTexture(textureData);
}

void Texture2D::loadTexture(std::vector<TextureData>& textureData) 
{    
    assert(textureData.size() == 1);
    
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Load image
    unsigned char* data = textureData[0].data;
    if (data) {
    GLenum format = 0;
    switch(textureData[0].nrChannels) {
        case 1: format = GL_RED; break;
        case 3: format = GL_RGB; break;
        case 4: format = GL_RGBA; break;
        default:
            std::cerr << "Unsupported nrChannels: " << textureData[0].nrChannels << std::endl;
            return;
    }
    glTexImage2D(GL_TEXTURE_2D, 0, format, textureData[0].width, textureData[0].height, 0, format, GL_UNSIGNED_BYTE, textureData[0].data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(textureData[0].data);
    } else {
        std::cout << "Failed to load texture" << std::endl;
    }
    // glBindVertexArray(0);

    // Set texture wrapping and filtering options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -2.0f);

}

void TextureCube::loadTexture(std::vector<TextureData>& textureData) 
{
    assert(textureData.size() == 6);
    GLenum faceText[6] = {
        GL_TEXTURE_CUBE_MAP_POSITIVE_X,
        GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
        GL_TEXTURE_CUBE_MAP_POSITIVE_Y,
        GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
        GL_TEXTURE_CUBE_MAP_POSITIVE_Z,
        GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
    };
    
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    for (unsigned int i = 0; i < 6; i++) {
        const auto& currentData = textureData[i].data;
        if (currentData)
        {
            GLenum internalFormat = (textureData[i].nrChannels == 3) ? GL_RGB8 : GL_RGBA8;
            GLenum format = (textureData[i].nrChannels == 3) ? GL_RGB : GL_RGBA;
            glTexImage2D(faceText[i], 0, internalFormat, textureData[i].width, textureData[i].height, 0, format, GL_UNSIGNED_BYTE, textureData[i].data);
            stbi_image_free(currentData);
        }
        else {
            std::cout << "Cubemap tex failed to load: " << textureData[i].name << std::endl;
        }
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

void Texture2D::bindTexture(ShaderProgram* shader, unsigned int textureUnit) {
        // Activate the desired texture unit
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        std::string finalName;
        // Create the uniform name (without numbering)
        if (!(uniform.compare("") == 0)) {
            finalName = uniform + "." + name;
        } else {
            finalName = name;
        }
        // Set the texture unit in the shader
        std::cout << "Binding texture: " << finalName << " to unit: " << textureUnit << std::endl;
        shader->setInt(finalName, textureUnit);

        // Bind the texture
        glBindTexture(GL_TEXTURE_2D, textureID);
}

void TextureCube::bindTexture(ShaderProgram* shader, unsigned int textureUnit) {
        // Activate the desired texture unit
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        std::string finalName;
        // Create the uniform name (without numbering)
        if (!(uniform.compare("") == 0)) {
            finalName = uniform + "." + name;
        } else {
            finalName = name;
        }
        // Set the texture unit in the shader
        std::cout << "Binding texture: " << finalName << " to unit: " << textureUnit << std::endl;
        shader->setInt(finalName, textureUnit);

        // Bind the texture
        glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
}

void Texture::setUniform(std::string uniform) {
    this->uniform = uniform;
}