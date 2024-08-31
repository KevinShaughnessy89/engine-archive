#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Shape;

class CollisionObject {

    public;
    CollisionObject();
        CollisionObject(VolumeType narrowBV, VolumeType broadBV);

        Shape* narrowBV;
        Shape* broadBV;
        VolumeType narrowVolumeType;
        VolumeType broadVolumeType;
        OctTree::AABB boundingBox;

        void setNarrowBV(Shape* shape) {
            narrowBV = shape;
        }
        void setBroadBV(Shape* shape) {
            broadBV = shape;
        }
        Shape* getNarrowBV() {
            return narrowBV;
        }
        Shape* getBroadBV() {
            return broadBV;
        }
};