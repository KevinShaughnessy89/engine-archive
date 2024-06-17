#ifndef _LIGHTSOURCE
#define _LIGHTSOURCE

struct DirectionalLight {
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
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
    PointLight(glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 direction, glm::vec3 ambient, 
               glm::vec3 diffuse, glm::vec3 specular) : position(position), constant(constant), linear(linear), quadratic(quadratic),
               direction(direction), ambient(ambient), diffuse(diffuse), specular(specular) {}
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
    SpotLight(glm::vec3 position, float constant, float linear, float quadratic, glm::vec3 direction, glm::vec3 ambient, 
               glm::vec3 diffuse, glm::vec3 specular, float cutoff, float outerCutOff) : position(position), constant(constant),
               linear(linear), quadratic(quadratic), direction(direction), ambient(ambient), diffuse(diffuse), specular(specular),
               cutOff(cutOff), outerCutOff(outerCutOff) {}
};

class LightSource : public Object {

    public:
        LightSource(int type, glm::vec3 position, glm::vec3 directionLight, glm::vec3 ambient, 
                    glm::vec3 diffuse, glm::vec3 specular, float constant, float linear, float quadratic,
                    float shininess, float cutOff, float outerCutOff);
        void LightSource setDirectionalShaders();
        void LightSource setPointShaders(int numLights);
        void LightSource::LightSource setSpotshaders();
        DirectionalLight DirectionalLightStruct;
        PointLight PointLightStruct;
        SpotLight SpotLightStruct;

    private:
        void* LightStruct;
};

#endif