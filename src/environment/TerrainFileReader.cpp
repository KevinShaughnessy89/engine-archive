#include "TerrainFileReader.hpp"
#include "core/Config.hpp"
#include <iostream>

TerrainFileReader::TerrainFileReader(const glm::ivec2& gridCoords, const std::unordered_map<glm::ivec2, TerrainFileIndexEntry, PairHash_1, PairEqual_1>& dataIndex) {
    stream_.open(Config::ProjectRootDir + "/assets/terrain_data.bin", std::ios::binary);

    if (!stream_) {
        std::cerr << "EOF or failed to load input stream for terrain serialization." << std::endl;
        return;
    }

    for (const auto& [key, value] : dataIndex) {
        if (key.x == gridCoords.x && key.y == gridCoords.y) {
        }
    }

    auto it = dataIndex.find(gridCoords);

    if (it == dataIndex.end()) {
        std::cerr << "dataIndex missing key ("
                << gridCoords.x << ", " << gridCoords.y << ")\n";
        return;
    }
    
    uint64_t dataOffset = it->second.dataOffset;

    stream_.seekg(dataOffset, std::ios::beg);

    stream_.read(reinterpret_cast<char*>(&header_), sizeof(header_));

    if (header_.magic != TERRAIN_MAGIC) {
        std::cerr << "Terrain magic number is corrupt. Check that the terrain_data file is still valid."
                  << std::endl;
        return;
    }

    valid_ = true;
}