#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"

LightManager::LightManager(ShaderProgram* shader) {
    this->shader = shader;
}

GLuint directionalLightSSBO;
GLuint pointLightsSSBO;
GLuint spotLightsSSBO;

void LightManager::initSSBOs() {

    glGenBuffers(1, &directionalLightsSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, pointLightsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, PointRegistry.size() * sizeof(PointRegistry), PointRegistry.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, pointLightsSSBO);

    glGenBuffers(1, &spotLightsSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, spotLightsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, SpotRegistry.size() * sizeof(SpotRegistry), SpotRegistry.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, spotLightsSSBO);

    glGenBuffers(1, &directionalLightSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, directionalLightSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, DirectionRegistry.size() * sizeof(DirectionRegistry), DirectionRegistry.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, directionalLightSSBO);
}

void LightManager::updateSSBOs() {
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, pointLightsSSBO);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, PointRegistry.size() * sizeof(PointRegistry), PointRegistry.data());

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, spotLightsSSBO);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, SpotRegistry.size() * sizeof(SpotRegistry), SpotRegistry.data());
    
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, directionalLightSSBO);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, DirectionRegistry.size() * sizeof(DirectionRegistry), DirectionRegistry.data());
}

void drawLights(ShaderProgram* shader) {
    
}

void addDirectionalLight(LightSource light) {
    DirectionRegistry.push_back(light);
}

void addPointLight(LightSource light) {
    PointRegistry.push_back(light);
}

void addSpotLight(LightSource light) {
    SpotRegistry.push_back(light);
}
