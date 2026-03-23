#include "pathfinder.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>

namespace {
struct Node {
    Position pos;
    int g = 0;
    int f = 0;
};

struct NodeCompare {
    bool operator()(const Node& a, const Node& b) const {
        return a.f > b.f;
    }
};

struct PositionHash {
    std::size_t operator()(const Position& p) const {
        return static_cast<std::size_t>(p.row) * 73856093u ^ static_cast<std::size_t>(p.col) * 19349663u;
    }
};

int heuristic(const Position& a, const Position& b) {
    return std::abs(a.row - b.row) + std::abs(a.col - b.col);
}

std::vector<Position> neighbors4(const Position& p) {
    return {
        Position{p.row - 1, p.col},
        Position{p.row + 1, p.col},
        Position{p.row, p.col - 1},
        Position{p.row, p.col + 1}
    };
}
}

std::vector<Position> Pathfinder::findPath(const GridMap& map, const Position& start, const Position& target) const {
    if (!map.isWalkable(start) || !map.isWalkable(target)) {
        throw std::invalid_argument("start and target must be walkable");
    }

    if (start == target) {
        return {start};
    }

    std::priority_queue<Node, std::vector<Node>, NodeCompare> open;
    std::unordered_map<Position, int, PositionHash> gScore;
    std::unordered_map<Position, Position, PositionHash> cameFrom;

    gScore[start] = 0;
    open.push(Node{start, 0, heuristic(start, target)});

    while (!open.empty()) {
        Node current = open.top();
        open.pop();

        if (current.pos == target) {
            std::vector<Position> path;
            Position cursor = target;
            path.push_back(cursor);
            while (cursor != start) {
                cursor = cameFrom.at(cursor);
                path.push_back(cursor);
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (const Position& n : neighbors4(current.pos)) {
            if (!map.isWalkable(n)) {
                continue;
            }

            int tentative = current.g + 1;
            auto it = gScore.find(n);
            if (it == gScore.end() || tentative < it->second) {
                cameFrom[n] = current.pos;
                gScore[n] = tentative;
                int f = tentative + heuristic(n, target);
                open.push(Node{n, tentative, f});
            }
        }
    }

    return {};
}
