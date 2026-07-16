#include "ShaderProgram.hpp"

#include "UniformName.hpp"
#include "core/PrecompiledHeader.hpp"

ShaderProgram::ShaderProgram(std::string vertexPath, std::string fragmentPath,
                             std::string geometryPath) {
    // 1. retrieve the vertex/fragment source code from filepath
    std::string vertexCode;
    std::string fragmentCode;
    std::string geometryCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    std::ifstream gShaderFile;
    // ensure ifstream objects can throw exceptions:
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    gShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try {
        // open files
        vShaderFile.open(Config::ProjectRootDir + "/" + vertexPath);
        fShaderFile.open(Config::ProjectRootDir + "/" + fragmentPath);
        std::stringstream vShaderStream, fShaderStream;
        // read file's buffer contents into streams
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        // close file handlers
        vShaderFile.close();
        fShaderFile.close();
        // convert stream into string
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
        // if geometry shader path is present, also load a geometry shader
        if (geometryPath != "") {
            gShaderFile.open(Config::ProjectRootDir + "/" + geometryPath);
            std::stringstream gShaderStream;
            gShaderStream << gShaderFile.rdbuf();
            gShaderFile.close();
            geometryCode = gShaderStream.str();
        }
    } catch (std::ifstream::failure& e) {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << strerror(errno)
                  << std::endl;
    }
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    // 2. compile shaders
    unsigned int vertex, fragment;
    // vertex shader
    vertex = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertex, 1, &vShaderCode, NULL);

    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    // fragment ShaderProgram
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    // if geometry shader is given, compile geometry shader
    unsigned int geometry;
    if (geometryPath != "") {
        const char* gShaderCode = geometryCode.c_str();
        geometry = glCreateShader(GL_GEOMETRY_SHADER);
        glShaderSource(geometry, 1, &gShaderCode, NULL);
        glCompileShader(geometry);
        checkCompileErrors(geometry, "GEOMETRY");
    }
    // shader Program
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    if (geometryPath != "") glAttachShader(ID, geometry);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");

    // delete the shaders as they're linked into our program now and no longer necessary
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (geometryPath != "") glDeleteShader(geometry);

    cacheActiveUniforms();  // Cache uniform locations after linking the program

    std::cout << "ShaderProgram created with ID: " << ID << std::endl;
}
// activate the shader
// ------------------------------------------------------------------------

void ShaderProgram::use() {
    glUseProgram(ID);
}
// utility uniform functions
// ------------------------------------------------------------------------
void ShaderProgram::setBool(const std::string& name, bool value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform1i(location, (int)value);
}
// ------------------------------------------------------------------------
void ShaderProgram::setInt(const std::string& name, int value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform1i(location, value);
}
// ------------------------------------------------------------------------
void ShaderProgram::setFloat(const std::string& name, float value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform1f(location, value);
}
// ------------------------------------------------------------------------
void ShaderProgram::setVec2(const std::string& name, const glm::vec2& value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform2fv(location, 1, &value[0]);
}
void ShaderProgram::setVec2(const std::string& name, float x, float y) {
    GLint location = getUniformLocation(name.c_str());
    glUniform2f(location, x, y);
}
// ------------------------------------------------------------------------
void ShaderProgram::setVec3(const std::string& name, const glm::vec3& value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform3fv(location, 1, &value[0]);
}
void ShaderProgram::setVec3(const std::string& name, float x, float y, float z) {
    GLint location = getUniformLocation(name.c_str());
    glUniform3f(location, x, y, z);
}
// ------------------------------------------------------------------------
void ShaderProgram::setVec4(const std::string& name, const glm::vec4& value) {
    GLint location = getUniformLocation(name.c_str());
    glUniform4fv(location, 1, &value[0]);
}
void ShaderProgram::setVec4(const std::string& name, float x, float y, float z, float w) {
    GLint location = getUniformLocation(name.c_str());
    glUniform4f(location, x, y, z, w);
}
// ------------------------------------------------------------------------
void ShaderProgram::setMat2(const std::string& name, const glm::mat2& mat) {
    GLint location = getUniformLocation(name.c_str());
    glUniformMatrix2fv(location, 1, GL_FALSE, &mat[0][0]);
}
// ------------------------------------------------------------------------
void ShaderProgram::setMat3(const std::string& name, const glm::mat3& mat) {
    GLint location = getUniformLocation(name.c_str());
    glUniformMatrix3fv(location, 1, GL_FALSE, &mat[0][0]);
}
// ------------------------------------------------------------------------
void ShaderProgram::setMat4(const std::string& name, const glm::mat4& mat) {
    GLint location = getUniformLocation(name.c_str());
    glUniformMatrix4fv(location, 1, GL_FALSE, &mat[0][0]);
}

// ------------------------------------------------------------------------
void ShaderProgram::setInt(const char* name, int value) {
    GLint location = getUniformLocation(name);
    glUniform1i(location, value);
}
void ShaderProgram::setFloat(const char* name, float value) {
    GLint location = getUniformLocation(name);
    glUniform1f(location, value);
}
void ShaderProgram::setVec2(const char* name, const glm::vec2& value) {
    GLint location = getUniformLocation(name);
    glUniform2fv(location, 1, &value[0]);
}
void ShaderProgram::setVec3(const char* name, const glm::vec3& value) {
    GLint location = getUniformLocation(name);
    glUniform3fv(location, 1, &value[0]);
}
void ShaderProgram::setVec4(const char* name, const glm::vec4& value) {
    GLint location = getUniformLocation(name);
    glUniform4fv(location, 1, &value[0]);
}
void ShaderProgram::setMat3(const char* name, const glm::mat3& mat) {
    GLint location = getUniformLocation(name);
    glUniformMatrix3fv(location, 1, GL_FALSE, &mat[0][0]);
}
void ShaderProgram::setMat4(const char* name, const glm::mat4& mat) {
    GLint location = getUniformLocation(name);
    glUniformMatrix4fv(location, 1, GL_FALSE, &mat[0][0]);
}

GLint ShaderProgram::getUniformLocation(const char* name) {
    // Check if the location is already cached
    auto it = uniformLocationCache.find(name);
    if (it != uniformLocationCache.end()) {
        return it->second;
    }

    // If not cached, query OpenGL for the location
    GLint location = glGetUniformLocation(ID, name);
    if (location == -1) {
        std::cerr << "Warning: uniform '" << name
                  << "' doesn't exist or is not used in shader program." << std::endl;
    }

    // Cache the location for future use
    uniformLocationCache[name] = location;
    return location;
}

void ShaderProgram::cacheActiveUniforms() {
    GLint numUniforms = 0;
    glGetProgramiv(ID, GL_ACTIVE_UNIFORMS, &numUniforms);

    for (GLint i = 0; i < numUniforms; i++) {
        char glName[256];
        GLsizei length;
        GLint size;
        GLenum type;
        glGetActiveUniform(ID, i, sizeof(glName), &length, &size, &type, glName);

        UniformName name = fromCString(glName);
        if (name != UniformName::Count) {
            uniformLocationCache[glName] = glGetUniformLocation(ID, glName);
        }
    }
}

void ShaderProgram::checkCompileErrors(GLuint shader, std::string type) {
    GLint success;
    GLchar infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- "
                      << std::endl;
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- "
                      << std::endl;
        }
    }
}
