#ifndef _DYNAMICOBJECT
#define _DYNAMICOBJECT

#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsPropertiesCalculator.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class DynamicObject : public PhysicsObject {
    private:
    PhysicsPropertiesCalculatorBase* physicsPropertiesCalculator;
    
    public:
        DynamicObject();
        DynamicObject(std::string UID, std::string filePath, glm::vec3 position, VolumeType narrowBoundingVolume);  
        void initFieldsDefault();      
        glm::vec3 angularPosition;
        glm::vec3 velocity;
        glm::vec3 angularVelocity;
        glm::vec3 acceleration;
        glm::vec3 angularAccleration;
        glm::mat3 inertiaTensorLocal;
        glm::mat3 inverseInertiaTensorLocal;
        glm::mat3 inverseInertiaTensorWorld;
        float inverseMass;
        float linearDamping;
        float angularDamping;
        glm::vec3 forceAcc;
        glm::vec3 localTorqueAcc;
        glm::vec3 worldTorqueAcc;
        void update(float duration) override;
        bool shouldSleep(float duration);
        void setPropertiesCalcBV();
        PhysicsProperties getBaseProperties();
        void drawAxes();
        void updateIitw();
        glm::vec3 getVelocityAtPoint(const glm::vec3& point) const;
        void addForce(const glm::vec3& force);
        void addForceAtPoint(glm::vec3 worldPoint, glm::vec3 worldForce);
        glm::vec3 localToWorldPoint(glm::vec3 localPoint);
        glm::vec3 localToWorldVector(glm::vec3 localVector);
        glm::vec3 worldToLocalPoint(glm::vec3 worldPoint);
        glm::vec3 worldToLocalVector(glm::vec3 worldVector);
        glm::mat3 getInverseInertiaTensorLocal(glm::mat3 inertiaTensor);
        glm::mat3 getInverseInertiaTensorWorld(glm::mat3 inertiaTensor);
        void integrate(float duration) override;
        void printMemberVariables() const;
        glm::vec3 getVelocity() { return velocity; }
        void setVelocity(glm::vec3 velocity) { this->velocity = glm::vec3(velocity); }
        float getInverseMass() { return inverseMass; }

};
#endif