#ifndef _LIGHTMANAGER
#define _LIGHTMANAGER

class LightManager {

    public:
        LightManager(ShaderProgram* shader);
        std::vector<LightSource> DirectionRegistry;
        std::vector<LightSource> PointRegistry;
        std::vector<LightSource> SpotRegistry;
        Draw(ShaderProgram* shader);
        void initSSBOs();
        void updateSSBOs();

    private:
        ShaderProgram* shader;
}

#endif