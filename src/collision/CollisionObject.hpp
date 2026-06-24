#pragma once

class Model;
class CollisionShape;
class PhysicsObject;
class AABB;
class Sphere;
class OBB;
class ConvexHull;
class CollisionShape;
enum class CollisionType : int;
enum class CollisionLevel : int;
struct GeometricData;

class CollisionObject {
   public:
    CollisionObject();
    CollisionObject(CollisionType collisionType);
    CollisionObject(CollisionType collisionType, CollisionShape* boundingVolume);
    void updateCollisionObject(Model* model);

    CollisionShape* boundingVolume;
    Sphere* boundingSphere;
    OBB* boundingBox;
    AABB* partitionVolume;
    CollisionType collisionType;

    virtual void initCollisionObject(GeometricData geoData);
    virtual GeometricData calculateGeometricData() = 0;
    void translateBoundingVolumes(const glm::vec3& translation);
    CollisionShape* getBoundingVolume() { return boundingVolume; }
    Sphere* getBoundingSphere() { return boundingSphere; }
    OBB* getBoundingBox() { return boundingBox; }
    AABB* getPartitionVolume() { return partitionVolume; }
    CollisionType getCollisionType() { return collisionType; }
    CollisionShape* getShape(CollisionLevel level);
};
