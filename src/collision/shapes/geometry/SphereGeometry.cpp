#include "SphereGeometry.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"

void SphereGeometry::defineBoundingVolume(Model* objectModel) {

    float* max = objectModel->getMaxCoordinates();
    float* min = objectModel->getMinCoordinates();

    initialCenter = glm::vec3 {
        max[0] - min[0],
        max[1] - min[1],
        max[2] - min[2]
    };

    currentCenter = initialCenter;
}

void SphereGeometry::update(PhysicsObject* obj) {
    this->currentCenter = glm::vec3(obj->modelMatrix * glm::vec4(this->initialCenter, 1.0f));
}

void SphereGeometry::setRadius(float radius) {
    this->radius = radius;
}
