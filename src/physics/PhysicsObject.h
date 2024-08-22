#ifndef _PHYSICSBODY
#define _PHYSICSBODY

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Model;
class Shape;

class PhysicsObject {

    public:
        const VolumeType BROAD_PHASE_BV = VolumeType::OBB;
        PhysicsObject();
        PhysicsObject(std::string UID, glm::vec3 position, std::string modelFilePath, VolumeType narrowBoundingVolume);
        VolumeType narrowVolumeType;
        VolumeType broadVolumeType;
        Shape* narrowBoundingVolume;
        Shape* broadBoundingVolume;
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
        bool isAwake;
        bool forceApplied;
        float sleepTimer;
        virtual void update(float duration) = 0;
        void setNarrowBoundingVolume(Shape* shape);
        void setBroadBoundingVolume();
        Shape* getNarrowBoundingVolume() const;
        Shape* getBroadBoundingVolume();
        void translate(glm::vec3 translation);
        void rotate(glm::vec3 rotationAngle);
        void setInitialPosition(glm::vec3 position);
        void setPositionXYZ(int axis, float value);
        void updateModelMatrix();
        void createRotationMatrix(const glm::mat3& principleAxes);
        void wake() { isAwake = true;}
        void sleep() { isAwake = false;}
        bool isSleeping() { return isAwake;}
        virtual void integrate(float duration) = 0;
        
        enum class ObjectType {
            DynamicObject,
            StaticObject,
            Projectile,
            LightSource
        };
        ObjectType assetType;
};

#endif