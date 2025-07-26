#include "Texture.hpp"
#include "rendering/ShaderProgram.hpp"

Texture::Texture(const std::string& name, const std::string& type,
                 const std::string& uniform)     
    :   name(name), type(type), uniform(uniform) {
            std::cout << "loading texture " << name << std::endl;
    }


Texture2D::Texture2D(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type, const std::string& uniform) 
    :   Texture(name, type, uniform)
{
    std::cout << "loading texture " << name << std::endl;
    loadTexture(textureData);
}

TextureCube::TextureCube(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type, const std::string& uniform)
    :   Texture(name, type, uniform) 
{
        std::cout << "loading texture " << name << std::endl;
    loadTexture(textureData);
}

TextureNormalMap::TextureNormalMap(std::vector<TextureData*>& textureData, const std::string& name, const std::string& type, const std::string& uniform)
    :   Texture(name, type, uniform) 
{
        std::cout << "loading texture " << name << std::endl;
    loadTexture(textureData);
}

void TextureNormalMap::loadTexture(std::vector<TextureData*>& textureData) {    
    assert(textureData.size() == 1);

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    unsigned char* data = textureData[0]->data;
    if (!data) {
        std::cerr << "Failed to load normal map texture" << std::endl;
        return;
    }

    int width = textureData[0]->width;
    int height = textureData[0]->height;
    int channels = textureData[0]->nrChannels;

    GLenum format = 0;
    GLenum internalFormat = GL_RGBA8; // Force linear format

    switch (channels) {
        case 3: format = GL_RGB; break;
        case 4: format = GL_RGBA; break;
        default:
            std::cerr << "Unsupported normal map format: " << channels << " channels\n";
            return;
    }

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    if (textureData[0]->wasCached) {
        delete[] data;
    } else {
        stbi_image_free(data);
    }
    delete textureData[0];

    // Texture wrapping: normal maps should tile cleanly
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Filtering: enable trilinear filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Sharpen LOD to preserve detail in mipmaps
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -2.0f);

    // Optional: Enable maximum anisotropic filtering for better angle quality
    GLfloat aniso = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &aniso);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, aniso);

        std::cout << "Binding texture: " << this->name << " textureID: " << textureID << std::endl;

}

void TextureNormalMap::bindTexture(ShaderProgram* shader, unsigned int textureUnit) {
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Build uniform name: e.g., "material.normalMap"
    std::string finalName = uniform.empty() ? name : (uniform + "." + name);
    shader->setInt(finalName, textureUnit);

    // std::cout << "Binding normal map texture \"" << finalName
    //           << "\" to unit " << textureUnit
    //           << " with ID: " << textureID << std::endl;
}



void Texture2D::loadTexture(std::vector<TextureData*>& textureData) 
{    
    assert(textureData.size() == 1);
    
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Load image
    unsigned char* data = textureData[0]->data;
    if (data) {
        GLenum format = 0;
        switch(textureData[0]->nrChannels) {
            case 1: format = GL_RED; break;
            case 3: format = GL_RGB; break;
            case 4: format = GL_RGBA; break;
            default:
                std::cerr << "Unsupported nrChannels: " << textureData[0]->nrChannels << std::endl;
                return;
        }
        glTexImage2D(GL_TEXTURE_2D, 0, format, textureData[0]->width, textureData[0]->height, 0, format, GL_UNSIGNED_BYTE, textureData[0]->data);
        glGenerateMipmap(GL_TEXTURE_2D);
    
        if (textureData[0]->wasCached) {
            delete[] data;
        } else {
            stbi_image_free(data);
        }
    } else {
            std::cout << "Binding texture: " << this->name << std::endl;
    }

    std::cout << "Binding texture: " << this->name << " textureID: " << textureID << std::endl;

    // glBindVertexArray(0);

    // Set texture wrapping and filtering options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -2.0f);

}

void TextureCube::loadTexture(std::vector<TextureData*>& textureData) 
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

        std::vector<std::string> faces = {
        "skybox_right",
        "skybox_left",
        "skybox_top",
        "skybox_bottom",
        "skybox_front",
        "skybox_back",
    };
    
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int i = 0;
    for (const auto& face : faces) {
        auto it = std::find_if(textureData.begin(), textureData.end(), [&](const TextureData* data) {
            return data->name == face;
        });

        std::cout << "reading face " << face << std::endl;

        if (it != textureData.end())
        {
            std::cout << "found texture named " << (*it)->name << std::endl;
            GLenum internalFormat = ((*it)->nrChannels == 3) ? GL_RGB8 : GL_RGBA8;
            GLenum format = ((*it)->nrChannels == 3) ? GL_RGB : GL_RGBA;
            glTexImage2D(faceText[i], 0, internalFormat, (*it)->width, (*it)->height, 0, format, GL_UNSIGNED_BYTE, (*it)->data);
            
            if ((*it)->wasCached) {
                delete[] (*it)->data;
            } else {
                stbi_image_free((*it)->data);
            }

            i++;
        }
        else {
            std::cout << "Cubemap tex failed to load" << std::endl;
        }
    }

        std::cout << "Binding texture: " << this->name << " textureID: " << textureID << std::endl;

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
        shader->setInt(finalName, textureUnit);
        // std::cout << "Binding texture " << finalName << " to unit " << textureUnit << " with ID: " << textureID << std::endl;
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
        shader->setInt(finalName, textureUnit);

        // Bind the texture
        glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
}

void Texture::setUniform(std::string uniform) {
    this->uniform = uniform;
}