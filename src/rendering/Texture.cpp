#include "Texture.hpp"
#include "rendering/ShaderProgram.hpp"

void Texture::loadTexture(const char* texturePath, std::string uniform) {
    
    this->uniform = uniform;

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Set texture wrapping and filtering options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -2.0f);

    // Load image
    data = stbi_load(texturePath, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = nrChannels == 4 ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(data);
    glBindVertexArray(0);
}

void Texture::bindTexture(ShaderProgram* shader, unsigned int textureUnit) {
        // Activate the desired texture unit
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        std::string finalName;
        // Create the uniform name (without numbering)
        if (!uniform.compare("")) {
            finalName = uniform + "." + name;
        } else {
            finalName = name;
        }
        // Set the texture unit in the shader
        shader->setInt(finalName, textureUnit);

        // Bind the texture
        glBindTexture(GL_TEXTURE_2D, textureID);
}

void Texture::setUniform(std::string uniform) {
    this->uniform = uniform;
}