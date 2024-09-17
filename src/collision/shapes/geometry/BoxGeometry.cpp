#include "BoxGeometry.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"


std::vector<EdgeSet> BoxGeometry::oppositeFaceIndices = {
        {std::make_pair(0, 1), std::array<std::pair<int, int>, 2>{std::make_pair(4, 5), std::make_pair(2, 3)}},
        {std::make_pair(2, 3), std::array<std::pair<int, int>, 2>{std::make_pair(0, 1), std::make_pair(6, 7)}},
        {std::make_pair(2, 0), std::array<std::pair<int, int>, 2>{std::make_pair(3, 1), std::make_pair(6, 4)}},
        {std::make_pair(3, 1), std::array<std::pair<int, int>, 2>{std::make_pair(2, 0), std::make_pair(7, 5)}},
        {std::make_pair(2, 6), std::array<std::pair<int, int>, 2>{std::make_pair(4, 0), std::make_pair(3, 7)}},
        {std::make_pair(7, 3), std::array<std::pair<int, int>, 2>{std::make_pair(5, 1), std::make_pair(6, 2)}},
        {std::make_pair(1, 5), std::array<std::pair<int, int>, 2>{std::make_pair(3, 7), std::make_pair(0, 4)}},
        {std::make_pair(4, 0), std::array<std::pair<int, int>, 2>{std::make_pair(1, 5), std::make_pair(2, 6)}},
        {std::make_pair(6, 4), std::array<std::pair<int, int>, 2>{std::make_pair(7, 5), std::make_pair(2, 0)}},
        {std::make_pair(6, 7), std::array<std::pair<int, int>, 2>{std::make_pair(4, 5), std::make_pair(2, 3)}},
        {std::make_pair(7, 5), std::array<std::pair<int, int>, 2>{std::make_pair(6, 4), std::make_pair(3, 1)}},
        {std::make_pair(5, 4), std::array<std::pair<int, int>, 2>{std::make_pair(0, 1), std::make_pair(6, 7)}}
    };

const std::vector<std::pair<int, int>> BoxGeometry::edgeIndices = {
    {0, 1}, {1, 3}, {3, 2}, {2, 0},  
    {4, 5}, {5, 7}, {7, 6}, {6, 4}, 
    {0, 4}, {1, 5}, {2, 6}, {3, 7} 
};

BoxGeometry::BoxGeometry() {


}