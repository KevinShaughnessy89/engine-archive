#pragma once

#include "components/collision/ShapeData.hpp"
#include "rendering/CameraMode.hpp"

struct CameraState {
    CameraMode cameraMode = CameraMode::FREE;
    bool modeChangedFlag = false;

    // Position and movement
    glm::vec3 cameraPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraVelocity = glm::vec3(0.0f);
    glm::vec3 cameraAcceleration = glm::vec3(0.0f);
    glm::vec3 deltaCameraPOS = glm::vec3(0.0f, 0.0f, 0.0f);

    int frameNumber = 0;

    // Orientation vectors
    glm::vec3 cameraForward = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 cameraRight = glm::vec3(0.0f);
    glm::vec3 cameraUp = glm::vec3(0.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f);
    glm::vec3 cameraLookAt = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 previousPosition = glm::vec3(0.f);

    // Rotation
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    float yaw = 0.0f;
    float pitch = 0.0f;

    // Physics state
    bool wasGrounded = false;
    bool isGrounded = false;
    float verticalVelocity = 0.0f;

    // Special positions
    glm::vec3 cameraBarycentricPosition = glm::vec3(0.0f);
    float headHeight = 20.75f;  // There is a minimum head height needed to clear steep slopes
                                // without losing grounding

    // Existing members
    double deltaTime = 0.0f;
    bool isValid = false;
    float cameraSpeed = 4000.f;

    float sphereRadius = 0.5f;

    SphereData cameraSphere;

    CameraState() {
        cameraSphere.radius = sphereRadius;
        cameraSphere.currentCenter = cameraPosition;
        cameraSphere.initialCenter = cameraPosition;
        cameraSphere.previousCenter = cameraPosition;
    }

    CameraState(glm::vec3 cameraPosition, glm::vec3 cameraLookAt, glm::vec3 cameraForward,
                double deltaTime, bool isGrounded)
        : cameraPosition(cameraPosition),
          cameraLookAt(cameraLookAt),
          cameraForward(cameraForward),
          deltaTime(deltaTime),
          isGrounded(isGrounded) {
        isValid = true;
    }
};