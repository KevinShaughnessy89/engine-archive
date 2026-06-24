#pragma once

class CollisionObject;
class CollisionShape;

struct BroadphaseCandidatePair {
    std::shared_ptr<CollisionObject> objectA;
    std::shared_ptr<CollisionObject> objectB;
};