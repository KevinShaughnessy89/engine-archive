#ifndef _PHYSICSBODY
#define _PHYSICSBODY

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class Model;

class PhysicsObject {

    public:
        PhysicsObject();
        PhysicsObject(std::string UID, glm::vec3 position, std::string modelFilePath, Shape::Type boundingVolume);
        Shape::Type volumeType;
        Model* objectModel;
        std::string UID;
        glm::vec3 position;
        glm::vec3 angularPosition;
        glm::mat4 translationMatrix;
        glm::mat3 rotationMatrix;
        glm::mat4 modelMatrix;
        glm::mat3 principleAxes;
        glm::vec3 centroid;
        float restitution;
        float friction;
        bool isActive;
        Shape* boundingVolume;
        
        void setBoundingVolume(Shape* shape) {
            boundingVolume = shape;
        }
        Shape* getBoundingVolume() const {
            return boundingVolume;
        }

        
        void translate(glm::vec3 translation);
        void rotate(glm::vec3 rotationAngle);
        void setInitialPosition(glm::vec3 position);
        void setPositionXYZ(int axis, float value);
        void updateModelMatrix();
        void createRotationMatrix(const glm::mat3& principleAxes);
        virtual void integrate(float duration) = 0;
        
        enum class Type {
            DynamicObject,
            StaticObject,
            Projectile,
            LightSource
        };
        Type assetType;
};

#endif