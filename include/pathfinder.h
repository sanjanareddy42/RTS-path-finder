#pragma once

#include <vector>

#include "grid_map.h"

class Pathfinder {
public:
    std::vector<Position> findPath(const GridMap& map, const Position& start, const Position& target) const;
};
