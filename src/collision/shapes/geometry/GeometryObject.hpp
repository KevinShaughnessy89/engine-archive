#pragma once

class Model;
class PhysicsObject;
class Model;

class GeometryObject {


    public:
        glm::vec3 closestPointOnLine(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const;
        virtual void defineBoundingVolume(Model* objectModel) = 0;
        virtual void update(PhysicsObject* obj) = 0;
};