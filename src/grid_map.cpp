#include "grid_map.h"

#include <stdexcept>

GridMap::GridMap(int rows, int cols) : rows_(rows), cols_(cols), cells_(static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols), CellType::Ground) {
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("rows and cols must be positive");
    }
}

int GridMap::rows() const {
    return rows_;
}

int GridMap::cols() const {
    return cols_;
}

bool GridMap::isInBounds(const Position& p) const {
    return p.row >= 0 && p.row < rows_ && p.col >= 0 && p.col < cols_;
}

bool GridMap::isWalkable(const Position& p) const {
    return isInBounds(p) && cellAt(p) == CellType::Ground;
}

CellType GridMap::cellAt(const Position& p) const {
    if (!isInBounds(p)) {
        throw std::out_of_range("position out of bounds");
    }
    return cells_[indexOf(p)];
}

void GridMap::setCell(const Position& p, CellType type) {
    if (!isInBounds(p)) {
        throw std::out_of_range("position out of bounds");
    }
    cells_[indexOf(p)] = type;
}

void GridMap::setStart(const Position& p) {
    if (!isWalkable(p)) {
        throw std::invalid_argument("start must be on walkable terrain");
    }
    start_ = p;
}

void GridMap::setTarget(const Position& p) {
    if (!isWalkable(p)) {
        throw std::invalid_argument("target must be on walkable terrain");
    }
    target_ = p;
}

const std::optional<Position>& GridMap::start() const {
    return start_;
}

const std::optional<Position>& GridMap::target() const {
    return target_;
}

std::size_t GridMap::indexOf(const Position& p) const {
    return static_cast<std::size_t>(p.row) * static_cast<std::size_t>(cols_) + static_cast<std::size_t>(p.col);
}
