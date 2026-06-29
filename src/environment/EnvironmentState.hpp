#pragma once

namespace EnvironmentState {
inline float globalMinHeight = std::numeric_limits<float>::max();
inline float globalMaxHeight = std::numeric_limits<float>::lowest();

inline glm::vec2 worldMin{};
inline glm::vec2 worldMax{};
}  // namespace EnvironmentState