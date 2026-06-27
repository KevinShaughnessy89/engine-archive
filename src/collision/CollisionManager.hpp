#include <typeindex>
#pragma onc

#include "collision/ContactManifold.hpp"
#include "collision/ContactResolver.hpp"
#include "common/PairHash.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

class PhysicsManager;
struct ContactPoint;
class OctTree;
// struct OctTree::Node;
struct CollisionResult;
class ContactManifold;

using ManifoldCallback = std::function<void(const ShapeData&, const ShapeData&, ContactManifold&,
                                            const CollisionResult&, ContactResolver&)>;
using DetectionCallback = std::function<CollisionResult(const ShapeData&, const ShapeData&)>;

class CollisionManager {
   public:
    CollisionManager() {}
    ContactResolver contactResolver;
    std::vector<ContactManifold> checkDynamicIntersections(
        std::vector<entt::entity> dynamicObjects);
    std::vector<ContactManifold> checkStaticGeometryIntersections(
        std::vector<entt::entity> dynamicObjects);
    CollisionResult checkIntersection(const ShapeData& objectA, const ShapeData& objectB);
    ContactManifold populatManifold(CollisionResult result, const ShapeData& objectA,
                                    const ShapeData& objectB);
    std::vector<ContactManifold> checkIntersectionsAtPoint(const glm::vec3& position,
                                                           const ShapeData& incidentVolume);
    void processCollisions(float duration);
    ContactManifold populateManifold(const ShapeData& objectA, const ShapeData& objectB,
                                     CollisionResult result);
    void initDispatch();
    void init();

    std::unordered_map<entt::entity, ContactManifold> thisFrameCollisions;
    std::unordered_map<std::pair<std::type_index, std::type_index>, DetectionCallback,
                       PairHash_typeindex_stdPair>
        detectionDispatch;
    std::unordered_map<std::pair<std::type_index, std::type_index>, ManifoldCallback,
                       PairHash_typeindex_stdPair>
        manifoldDispatch;

    template <typename A, typename B>
    void registerDetectionFn(
        std::function<CollisionResult(const ShapeData&, const ShapeData&)> fn) {
        auto key = std::make_pair(std::type_index(typeid(A)), std::type_index(typeid(B)));
        detectionDispatch[key] = fn;

        if constexpr (!std::is_same_v<A, B>) {
            auto reverseKey =
                std::make_pair(std::type_index(typeid(A)), std::type_index(typeid(B)));

            detectionDispatch[reverseKey] = [fn](const ShapeData& a,
                                                 const ShapeData& b) -> CollisionResult {
                return fn(b, a);
            };
        }
    }
    template <typename A, typename B>
    void registerManifoldFn(ManifoldCallback fn) {
        auto key = std::make_pair(std::type_index(typeid(A)), std::type_index(typeid(B)));
        this->manifoldDispatch[key] = fn;

        if constexpr (!std::is_same_v<A, B>) {
            auto reverseKey =
                std::make_pair(std::type_index(typeid(B)), std::type_index(typeid(A)));
            detectionDispatch[reverseKey] = [fn](const ShapeData& a, const ShapeData& b,
                                                 ContactManifold& manifold, CollisionResult& result,
                                                 ContactResolver& resolver) -> ContactManifold {
                fn(b, a, manifold, result, resolver);  // flip only the shapes
            };
        }
    }

   private:
};