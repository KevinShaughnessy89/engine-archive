#ifndef _LIGHTMANAGER
#define _LIGHTMANAGER
#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightSource.hpp"
class ShaderProgram;
class PhysicsObject;

class LightManager {

    public:
        LightManager();
        GLuint directionalLightUBO;
        GLuint pointLightUBO;
        GLuint spotLightUBO;
        static int numDirLights;
        static int numPointLights;
        static int numSpotLights;
        void printUBOShaderData();
        void PrintRegistries();
        std::vector<LightSource*> LightSourceRegistry;
        std::vector<DirectionalLight> DirectionalStructRegistry;
        std::vector<PointLight> PointStructRegistry;
        std::vector<SpotLight> SpotStructRegistry;
        void Draw(ShaderProgram* shader);
        void addLightSource(LightSource* light);
        void initUBOs();
        void updateUBOs();

    private:
        
};

#endif