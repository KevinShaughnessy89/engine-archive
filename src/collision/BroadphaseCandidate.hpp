#pragma once

class CollisionObject;
class CollisionShape;

struct BroadphaseCandidate {
    std::shared_ptr<CollisionObject> dynamicObject;
    std::vector<std::shared_ptr<CollisionShape>> staticGeometry;
};