#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/shapes/CollisionShape.hpp"

struct EnemyAsset {
    std::string UID;
    std::string filepath;
    float health;
    float inverseMass;
    glm::vec4 position;
    CollisionType boundingVolume;

    EnemyAsset() { UID, filepath = ""; }

    bool operator==(const EnemyAsset& T) const {
        return (this->UID == T.UID && this->filepath == T.filepath);
    }

    size_t operator()(const EnemyAsset& T) const { return std::hash<std::string>()(T.UID); }
};
