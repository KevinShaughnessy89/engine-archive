#include "WorldObjectProvider.hpp"

void WorldObjectProvider::addProvider(const std::unique_ptr<ICollisionProvider> provider) {
    providers.push_back(provider);
}

SweepReturnVector WorldObjectProvider::sweep() {
    
    SweepReturnVector results;
    
    for (auto provider : providers) {
        SweepReturnPair temp = provider.sweep();
        results.push_back(temp);
    }

    return results;
}