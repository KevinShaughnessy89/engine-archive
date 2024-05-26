#ifndef _OBJECT
#define _OBJECT

#include "IOpenGL.h"
#include "Model.h"
#include "ShaderProgram.h"
#include <numeric>

class Object {


    protected:
        float mass;
        float inverseMass;
        glm::vec4 position;
        glm::vec3 velocity;
        glm::vec3 acceleration;
        glm::quat orientation;
        glm::vec3 angularVelocity;
        glm::mat4x4 transformMatrix;
        glm::mat3x3 inverseInertiaTensor;
        glm::mat3x3 inverseInertiaTensorWorld;
        float linearDamping;
        float angularDamping;
        glm::vec3 forceAcc;
        glm::vec3 torqueAcc;

        Model* objectModel;

    public:
        Object(std::string path);
        float calculateMass();
        void setMass(float mass) {this->mass = mass; this->inverseMass = 1 / mass;}
        void setInverseMass(float inverseMass) {this->inverseMass = inverseMass;}
        glm::vec4 getPosition() { return position; }
        glm::vec4 getPointInWorldSpace(glm::vec4 point);
        void integrate(float duration);
        void updatePositionInShader();
        void draw(ShaderProgram &shader);
        void clearForceAccumulators();
        void addForce(glm::vec3 force) {forceAcc += force;}
        void calculateDerivedData();
        void setInverseInertiaTensor(glm::mat3x3 inertiaTensor);
        void addForceAtPoint(const glm::vec3 &force, const glm::vec4 &point);
        void addForceAtBodyPoint(const glm::vec3 &force, const glm::vec4 &point);
        inline void _calculateTransformMatrix(glm::mat4x4 &transformMatrix, const glm::vec4 &position, const glm::quat &orientation);
        inline void _transformInertiaTensor(glm::mat3x3 &iitWorld, const glm::quat &q, const glm::mat3x3 &iitBody, const glm::mat4x4 &rotmat);
};

#endif