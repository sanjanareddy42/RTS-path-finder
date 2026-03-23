#pragma once

#include <string>

#include "grid_map.h"

class JsonTilemapIO {
public:
    static GridMap loadFromFile(const std::string& filePath);
    static void writeToFile(const std::string& filePath, const GridMap& map);
};
