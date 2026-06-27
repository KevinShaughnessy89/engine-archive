#pragma once

#include "CameraManagerStructs.hpp"
#include "collision/KinematicResolver.hpp"

class CameraController {
   public:
    CameraMode cameraMode;
    KinematicResolver resolver;

    void Update(double deltaTime);
};