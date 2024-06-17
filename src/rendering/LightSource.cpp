#include "/home/kevinshaughnessy89/engine/src/rendering/LightSource.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

std::string[] lightTypes = {
    "directional",
    "point",
    "spot"
};


LightSource::LightSource(std::string type, glm::vec3 position, glm::vec3 directionLight, glm::vec3 ambient, 
                         glm::vec3 diffuse, glm::vec3 specular, float constant, float linear, float quadratic,
                         float shininess, float cutOff, float outerCutOff)
                        : Object() {
    this->position = position;
    this-UID = type;
    this->directionLight = directionLight;
    this->ambient = ambient;
    this->diffuse = diffuse;
    this->specular = specular;
    this->constant = constant;
    this->linear = linear;
    this->quadratic = quadratic;
    this->shininess = shininess;
    this->cutOff = cutOff;
    this->outerCutOff = outerCutOff;

    if (type == 0) this->LightStruct = createDirectionalStruct();
    if (type == 1) this->LightStruct = createPointLightStruct();
    if (type == 2) this->LightStruct = createSpotLightStruct();
}

DirectionalLight LightSource::createDirectionalStruct() {
    return DirectionalLight(this->direction, this->ambient, this->diffuse, this->specular);
}

PointLight LightSource::createPointLightStruct {
    return PointLight(this->position, this->constant, this->linear, this->quadratic, this->direction, this->ambient, 
               this->diffuse, this->specular);
}

SpotLight LightSource::createSpotLightStruct {
    return SpotLight(this->position, this->constant, this->linear, this->quadratic, this->direction, this->ambient, 
               this->diffuse, this->specular, this->cutoff, this->outerCutOff)
}
void LightSource::LightSource setDirectionalShaders() {
    shader->setVec3("DirLight.direction", this->directionLight);
    shader->setVec3("DirLight.ambient", this->ambient);
    shader->setVec3("DirLight.diffuse", this->diffuse);
    shader->setVec3("DirLight.specular", this->specular);
}

void LightSource::LightSource setPointShaders(int numLights) {
    for (int i = 0; i < numLights; i++) {
        shader->setVec3("pointLights[" + i + "].position" , this->position);
        shader->setVec3("pointLights[" + i + "].ambient" , this->ambient);
        shader->setVec3("pointLights[" + i + "].diffuse" , this->diffuse);
        shader->setVec3("pointLights[" + i + "].specular" , this->specular);
        shader->setFloat("pointLights[" + i + "].constant" , this->constant);
        shader->setFloat("pointLights[" + i + "].linear" , this->linear);
        shader->setFloat("pointLights[" + i + "].quadratic" , this->quadratic);
        shader->setFloat("Material.shininess", this->shininess);
    }
}

void LightSource::LightSource setSpotshaders() {
        shader->setVec3("spotLight.position" , this->position);
        shader->setVec3("spotLight.direction" , this->ambient);
        shader->setVec3("spotLight.diffuse" , this->diffuse);
        shader->setVec3("spotLight.specular" , this->specular);
        shader->setFloat("spotLight.constant" , this->constant);
        shader->setFloat("spotLight.linear" , this->linear);
        shader->setFloat("spotLight.quadratic" , this->quadratic);
        shader->setFloat("spotLight.outerCutOff" , this->outerCutOff);
        shader->setFloat("spotLight.cutOff", this->cutOff);
        shader->setFloat("Material.shininess", this->shininess);
}