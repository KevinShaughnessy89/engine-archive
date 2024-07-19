#ifndef _LIGHTSOURCE
#define _LIGHTSOURCE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"

class ShaderProgram;

struct DirectionalLight {
    glm::vec3 direction;
    glm::vec3 ambient; 
    glm::vec3 diffuse;
    glm::vec3 specular;
    DirectionalLight() : direction(glm::vec3(0.0f, 0.0f, 0.0f)), ambient(glm::vec3(0.0f, 0.0f, 0.0f)), diffuse(glm::vec3(0.0f, 0.0f, 0.0f)), specular(glm::vec3(0.0f, 0.0f, 0.0f)) {}
    DirectionalLight(glm::vec3 direction, glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular) : direction(direction),
                     ambient(ambient), diffuse(diffuse), specular(specular) {}
};

struct PointLight {
    glm::vec3 position;
    float constant;
    float linear;
    float quadratic;
    glm::vec3 ambient; 
    glm::vec3 diffuse; 
    glm::vec3 specular; 
    PointLight() : position(glm::vec3(0.0f, 0.0f, 0.0f)), constant(0.0f), linear(0.0f), quadratic(0.0f), ambient(glm::vec3(0.0f, 0.0f, 0.0f)),
                   diffuse(glm::vec3(0.0f, 0.0f, 0.0f)), specular(glm::vec3(0.0f, 0.0f, 0.0f)) {}
    PointLight(glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 ambient, 
               glm::vec3 diffuse, glm::vec3 specular) : position(position), constant(constant), linear(linear), quadratic(quadratic),
               ambient(ambient), diffuse(diffuse), specular(specular) {}
};

struct SpotLight {
    glm::vec3 position;
    glm::vec3 direction;
    float cutOff;   
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    SpotLight() : position(glm::vec3(0.0f, 0.0f, 0.0f)), direction(glm::vec3(0.0f, 0.0f, 0.0f)), cutOff(0.0f), outerCutOff(0.0f), constant(0.0f), linear(0.0f), quadratic(0.0f),
                  ambient(glm::vec3(0.0f, 0.0f, 0.0f)), diffuse(glm::vec3(0.0f, 0.0f, 0.0f)), specular(glm::vec3(0.0f, 0.0f, 0.0f)) {}
    SpotLight(glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 direction, glm::vec3 ambient, 
               glm::vec3 diffuse, glm::vec3 specular, float cutoff, float outerCutOff) : position(position), constant(constant),
               linear(linear), quadratic(quadratic), direction(direction), ambient(ambient), diffuse(diffuse), specular(specular),
               cutOff(cutOff), outerCutOff(outerCutOff) {}
};

class LightSource : public PhysicsObject {

    public:
        int type;
        glm::vec3 position;
        glm::vec3 direction;
        float cutOff;
        float outerCutOff;
        float constant;
        float linear;
        float quadratic;
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular; 
        LightSource(std::string UID, std::string modelFilePath, int type, glm::vec3 position, glm::vec3 direction, glm::vec3 ambient, 
                         glm::vec3 diffuse, glm::vec3 specular, float constant, float linear, float quadratic,
                         float cutOff, float outerCutOff);
        void setDirectionalShaders(ShaderProgram* shader);
        void setPointShaders(ShaderProgram* shader);
        void setSpotshaders(ShaderProgram* shader);
        DirectionalLight createDirectionalStruct();
        PointLight createPointLightStruct();
        SpotLight createSpotLightStruct();
        void update(float duration) override;
        void integrate(float duration) override;
        DirectionalLight DirectionalLightStruct;
        PointLight PointLightStruct;
        SpotLight SpotLightStruct;

    private:
        int TYPE;
};

#endif