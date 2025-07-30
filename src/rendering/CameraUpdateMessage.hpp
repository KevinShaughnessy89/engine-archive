#pragma once

#include "core/FrameCounter.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/CameraManagerStructs.hpp"

struct CameraUpdateMessage {
    double logicalTime = 0.f;

    // Position and movement
    glm::vec3 originalCameraPosition = glm::vec3(0.0f);
    glm::vec3 updatedCameraPosition = glm::vec3(0.0f);
    glm::vec3 cameraVelocity = glm::vec3(0.0f);
    glm::vec3 cameraAcceleration = glm::vec3(0.0f);

    // Orientation vectors
    glm::vec3 cameraForward = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 cameraRight = glm::vec3(0.0f);
    glm::vec3 cameraUp = glm::vec3(0.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f);
    glm::vec3 cameraLookAt = glm::vec3(0.0f, 0.0f, 0.0f);

    // Rotation
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    float yaw = 0.0f;
    float pitch = 0.0f;

    // Physics state
    bool wasGrounded = false;
    bool isGrounded = false;
    float verticalVelocity = 0.0f;

    // Existing members
    CameraMode mode;
    float deltaTime = 0.0f;
    bool isComplete = false;
    uint64_t frameNumber = Global::frameCounter;

    CameraUpdateMessage() {}

    CameraUpdateMessage(const CameraUpdateMessage& other)
        : originalCameraPosition(other.originalCameraPosition),
          updatedCameraPosition(other.updatedCameraPosition),
          cameraVelocity(other.cameraVelocity),
          cameraAcceleration(other.cameraAcceleration),
          cameraForward(other.cameraForward),
          cameraRight(other.cameraRight),
          cameraUp(other.cameraUp),
          cameraTarget(other.cameraTarget),
          cameraLookAt(other.cameraLookAt),
          orientation(other.orientation),
          yaw(other.yaw),
          pitch(other.pitch),
          wasGrounded(other.wasGrounded),
          logicalTime(other.logicalTime),
          isGrounded(other.isGrounded),
          verticalVelocity(other.verticalVelocity),
          mode(other.mode),
          deltaTime(other.deltaTime),
          isComplete(other.isComplete),
          frameNumber(other.frameNumber) {}
};