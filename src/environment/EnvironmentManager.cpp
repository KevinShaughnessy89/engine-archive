#include "EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

void EnvironmentManager::draw(ShaderProgram* shader) {
    terrain.render(shader);
}

void EnvironmentManager::init() {
    terrain.init("/home/kevinshaughnessy89/engine/assets/models/tileable-grass_clover_TT7010116.png");
}

Terrain* EnvironmentManager::getTerrain() {
    return &terrain;
}