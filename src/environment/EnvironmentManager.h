#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER
#include "/home/kevinshaughnessy89/engine/src/environment/GroundPlane.h"

class ShaderProgram;


class EnvironmentManager {
    public:
        EnvironmentManager() {}
        void addObject(GroundPlane groundPlane);
        void draw(ShaderProgram* shader);
        void initGroundPlane();
        std::vector<GroundPlane> EnvironmentRegistry;
    private:
};

#endif
