#pragma once

using CollisionResultPtr = std::shared_ptr<CollisionResult>;
using ContactManifoldPtr = std::shared_ptr<ContactManifold>;
using SweepReturnVector = std::vector<std::pair<std::vector<CollisionGeometryCandidatePair>, std::vector<std::shared_ptr<CollisionObject>>>>;
using SweepReturnPair = std::pair<std::vector<CollisionGeometryCandidatePair>, std::vector<std::shared_ptr<CollisionObject>>>;
using CollisionShapePtr = std::shared_ptr<CollisionShape>;
