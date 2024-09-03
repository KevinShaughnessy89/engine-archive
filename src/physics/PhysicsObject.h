#ifndef _PHYSICSBODY
#define _PHYSICSBODY

class Model;
class CollisionShape;

class PhysicsObject : public CollisionObject {

    public:
    PhysicsObject();
        PhysicsObject(std::string UID, glm::vec3 position, std::string modelFilePath, VolumeType narrowBV, VolumeType broadBV);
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
        void initPhysicsObject();
        virtual void update(float duration) = 0;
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