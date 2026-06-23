#pragma once

class CollisionObject;
struct CollisionResult;

struct CollisionEvent {
    CollisionObject* obj1;
    CollisionObject* obj2;
    CollisionResult* result;

    // Constructors
    CollisionEvent(CollisionObject* o1, CollisionObject* o2, CollisionResult* result) :
        obj1(o1), obj2(o2), result(result) {}
    CollisionEvent() : obj1(nullptr), obj2(nullptr), result(nullptr) {};                                     
}
