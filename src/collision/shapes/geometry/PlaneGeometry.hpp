#pragma once

class Model;
class PhysicsObject;

class PlaneGeometry : GeometryObject{

    public:
        glm::vec3 normal;
        float offset;
        glm::vec3 pointOnPlane;
        glm::vec3 min;
        glm::vec3 max;
        
        
        PlaneGeometry(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC);
        void defineBoundingVolume(Model* objectModel) override {}
        void update(PhysicsObject* obj) override {}
        bool isPointOnPlane(const glm::vec3& point);
};
