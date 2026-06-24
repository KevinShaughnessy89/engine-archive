#include "WorldObjects.hpp"

void WorldObjects::addProvider(const std::shared_ptr<ICollisionProvider> provider) {
    providers.push_back(provider);
}

std::vector<std::shared_ptr<BroadphaseCandidatePair>> WorldObjects::query(const glm::vec3& position, float radius) {
    std::vector<std::shared_ptr<BroadphaseCandidatePair>> results;

    for (auto provider : providers) {
        auto temp = provider.query(position, radius);
        results.insert(results.end(), temp.begin(), temp.end());
    }

    return results;
}

std::vector<std::shared_ptr<BroadphaseCandidatePair>> WorldObjects::sweep() {
    
    std::vector<std::shared_ptr<BroadphaseCandidatePair>> results;
    
    for (auto provider : providers) {
        auto temp = provider.sweep();
        results.insert(results.end(), temp.begin(), temp.end());
    }

    return results;
}