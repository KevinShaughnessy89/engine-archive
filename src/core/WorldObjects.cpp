#include "WorldObjects.hpp"

void WorldObjects::addProvider(const std::shared_ptr<ICollisionProvider> provider) {
    providers.push_back(provider);
}

std::vector<std::shared_ptr<CollisionObject>> WorldObjects::query(const glm::vec3& start, const glm::vec3& end) {
    
    std::vector<std::shared_ptr<CollisionObject>> results;
    
    for (auto provider : providers) {
        auto temp = provider.sweep(start, end);
        results.insert(results.end(), temp.begin(), temp.end());
    }

    return results;
}