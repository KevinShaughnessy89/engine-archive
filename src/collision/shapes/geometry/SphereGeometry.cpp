#include "SphereGeometry.h"

void Sphere::defineBoundingVolume(Model* objectModel) {

    float* max = objectModel->getMaxCoordinates();
    float* min = objectModel->getMinCoordinates();

    center = glm::vec3 {
        max[0] - min[0],
        max[1] - min[1],
        max[2] - min[2]
    };
}

void Sphere::setRadius(float radius) {
    this->radius = radius;
}
