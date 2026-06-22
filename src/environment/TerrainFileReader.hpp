#pragma once
#include <unordered_map>
#include <fstream>
#include <glm/vec2.hpp>
#include "TerrainFileHeader.hpp" 
#include "common/PairHash.hpp"

class TerrainFileReader {
public:
    explicit TerrainFileReader(const glm::ivec2& gridCoords, const std::unordered_map<glm::ivec2, TerrainFileIndexEntry, PairHash_1, PairEqual_1>& dataIndex);

    bool isValid() const { return valid_; }
    const TerrainFileHeader& header() const { return header_; }
    std::ifstream& stream() { return stream_; }

private:
    std::ifstream     stream_;
    TerrainFileHeader header_{};
    bool              valid_ = false;
};