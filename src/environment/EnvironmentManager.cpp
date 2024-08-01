#include "EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

void EnvironmentManager::draw(ShaderProgram* shader) {
    terrain.render(shader);
}

void EnvironmentManager::init() {
    terrain.init();
}