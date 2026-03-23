#pragma once

#include <optional>
#include <vector>

struct Position {
    int row = 0;
    int col = 0;

    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

enum class CellType {
    Ground,
    Elevated
};

class GridMap {
public:
    GridMap(int rows, int cols);

    int rows() const;
    int cols() const;

    bool isInBounds(const Position& p) const;
    bool isWalkable(const Position& p) const;

    CellType cellAt(const Position& p) const;
    void setCell(const Position& p, CellType type);

    void setStart(const Position& p);
    void setTarget(const Position& p);

    const std::optional<Position>& start() const;
    const std::optional<Position>& target() const;

private:
    int rows_;
    int cols_;
    std::vector<CellType> cells_;
    std::optional<Position> start_;
    std::optional<Position> target_;

    std::size_t indexOf(const Position& p) const;
};
