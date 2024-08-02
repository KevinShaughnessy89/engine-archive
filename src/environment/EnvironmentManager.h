#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

class ShaderProgram;


class EnvironmentManager {
    public:
        EnvironmentManager() : terrain(100.0f, 100.0f, 20.0f)  {}
        void init();
        void draw(ShaderProgram* shader);
        Terrain terrain;
        Terrain* getTerrain();
    private:
};

#endif
