#pragma once

#include "CameraMode.hpp"
#include "collision/KinematicResolver.hpp"
#include "components/rendering/CameraState.hpp"
#include "entt-main/src/entt/entt.hpp"

class CameraController {
   public:
    static entt::entity activeCamera;

    static void Update(double deltaTime);
    static CameraState& getCameraState(entt::entity cameraEntity);
    static void init();
};