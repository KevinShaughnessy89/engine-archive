#pragma once

class SphereGeometry : public GeometryObject {

    public:
        glm::vec3 center;
        float radius;
        SphereGeometry() = default;
        void setRadius(float radius);
         void defineBoundingVolumes(Model* objectModel);
         void update(PhysicsObject* obj);
};