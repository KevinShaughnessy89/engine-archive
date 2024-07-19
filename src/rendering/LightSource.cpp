#include "/home/kevinshaughnessy89/engine/src/rendering/LightSource.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

LightSource::LightSource(std::string UID, std::string modelFilePath, int type, glm::vec3 position, glm::vec3 direction, glm::vec3 ambient, 
                         glm::vec3 diffuse, glm::vec3 specular, float constant, float linear, float quadratic,
                         float cutOff, float outerCutOff)
                        : PhysicsObject(UID, position, modelFilePath, Shape::Type::AABB) {
    this->position = position;
    this->direction = direction;
    this->ambient = ambient;
    this->diffuse = diffuse;
    this->specular = specular;
    this->constant = constant;
    this->linear = linear;
    this->quadratic = quadratic;
    this->cutOff = cutOff;
    this->outerCutOff = outerCutOff;
    this->type = type;
    if (type == 0) {
        this->DirectionalLightStruct = DirectionalLight(this->direction, this->ambient, this->diffuse, this->specular);
    }
    if (type == 1) {
        this->PointLightStruct = PointLight(this->position, this->constant, this->linear, this->quadratic, this->ambient, 
               this->diffuse, this->specular);
    }
    if (type == 2) {
        this->SpotLightStruct = SpotLight(this->position, this->constant, this->linear, this->quadratic, this->direction, this->ambient, 
               this->diffuse, this->specular, this->cutOff, this->outerCutOff);
    }
    std::cout << "created light source" << std::endl;
}

DirectionalLight LightSource::createDirectionalStruct() {
    return DirectionalLight(this->direction, this->ambient, this->diffuse, this->specular);
}

PointLight LightSource::createPointLightStruct() {
    return PointLight(this->position, this->constant, this->linear, this->quadratic, this->ambient, 
               this->diffuse, this->specular);
}

SpotLight LightSource::createSpotLightStruct() {
    return SpotLight(this->position, this->constant, this->linear, this->quadratic, this->direction, this->ambient, 
               this->diffuse, this->specular, this->cutOff, this->outerCutOff);
}

void LightSource::setDirectionalShaders(ShaderProgram* shader) {
    shader->setVec3("DirLight.direction", this->direction);
    shader->setVec3("DirLight.ambient", this->ambient);
    shader->setVec3("DirLight.diffuse", this->diffuse);
    shader->setVec3("DirLight.specular", this->specular);
}

void LightSource::setPointShaders(ShaderProgram* shader) {
    for (int i = 0; i < 100; i++) {
        shader->setVec3("pointLights[" + std::to_string(i) + "].position" , this->position);
        shader->setVec3("pointLights[" + std::to_string(i) + "].ambient" , this->ambient);
        shader->setVec3("pointLights[" + std::to_string(i) + "].diffuse" , this->diffuse);
        shader->setVec3("pointLights[" + std::to_string(i) + "].specular" , this->specular);
        shader->setfloat("pointLights[" + std::to_string(i) + "].constant" , this->constant);
        shader->setfloat("pointLights[" + std::to_string(i) + "].linear" , this->linear);
        shader->setfloat("pointLights[" + std::to_string(i) + "].quadratic" , this->quadratic);
    }
}

void LightSource::setSpotshaders(ShaderProgram* shader) {
        shader->setVec3("spotLight.position" , this->position);
        shader->setVec3("spotLight.direction" , this->ambient);
        shader->setVec3("spotLight.diffuse" , this->diffuse);
        shader->setVec3("spotLight.specular" , this->specular);
        shader->setfloat("spotLight.constant" , this->constant);
        shader->setfloat("spotLight.linear" , this->linear);
        shader->setfloat("spotLight.quadratic" , this->quadratic);
        shader->setfloat("spotLight.outerCutOff" , this->outerCutOff);
        shader->setfloat("spotLight.cutOff", this->cutOff);
}

void LightSource::update(float duration) {
    return;
}

void LightSource::integrate(float duration) {
    return;
}