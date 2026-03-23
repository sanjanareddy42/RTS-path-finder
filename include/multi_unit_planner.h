#pragma once

#include <vector>

#include "grid_map.h"

class MultiUnitPlanner {
public:
    std::vector<std::vector<Position>> plan(
        const GridMap& map,
        const std::vector<Position>& starts,
        const std::vector<Position>& targets,
        int maxSteps = 1024
    ) const;
};
