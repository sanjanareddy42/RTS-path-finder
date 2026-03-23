#include "multi_unit_planner.h"

#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

#include "pathfinder.h"

namespace {
struct PositionHash {
    std::size_t operator()(const Position& p) const {
        return static_cast<std::size_t>(p.row) * 73856093u ^ static_cast<std::size_t>(p.col) * 19349663u;
    }
};

bool isUnique(const std::vector<Position>& values) {
    std::unordered_set<Position, PositionHash> s;
    for (const auto& v : values) {
        if (s.find(v) != s.end()) {
            return false;
        }
        s.insert(v);
    }
    return true;
}
}

std::vector<std::vector<Position>> MultiUnitPlanner::plan(
    const GridMap& map,
    const std::vector<Position>& starts,
    const std::vector<Position>& targets,
    int maxSteps
) const {
    if (starts.empty()) {
        return {};
    }
    if (starts.size() != targets.size()) {
        throw std::invalid_argument("starts and targets must have same size");
    }
    if (!isUnique(starts) || !isUnique(targets)) {
        throw std::invalid_argument("starts and targets must be unique");
    }
    if (maxSteps <= 0) {
        throw std::invalid_argument("maxSteps must be positive");
    }

    for (const auto& p : starts) {
        if (!map.isWalkable(p)) {
            throw std::invalid_argument("all starts must be walkable");
        }
    }
    for (const auto& p : targets) {
        if (!map.isWalkable(p)) {
            throw std::invalid_argument("all targets must be walkable");
        }
    }

    Pathfinder pathfinder;
    std::vector<std::vector<Position>> staticPaths(starts.size());
    for (std::size_t i = 0; i < starts.size(); ++i) {
        staticPaths[i] = pathfinder.findPath(map, starts[i], targets[i]);
        if (staticPaths[i].empty()) {
            throw std::runtime_error("no single-unit path exists for one or more units");
        }
    }

    std::vector<std::vector<Position>> timeline(starts.size());
    std::vector<std::size_t> progress(starts.size(), 0);
    std::vector<Position> current = starts;

    for (std::size_t i = 0; i < starts.size(); ++i) {
        timeline[i].push_back(starts[i]);
    }

    for (int step = 0; step < maxSteps; ++step) {
        bool allReached = true;
        for (std::size_t i = 0; i < starts.size(); ++i) {
            if (current[i] != targets[i]) {
                allReached = false;
                break;
            }
        }
        if (allReached) {
            return timeline;
        }

        std::vector<Position> proposed = current;
        for (std::size_t i = 0; i < starts.size(); ++i) {
            if (current[i] == targets[i]) {
                proposed[i] = current[i];
                continue;
            }
            std::size_t nextIdx = progress[i] + 1;
            if (nextIdx < staticPaths[i].size()) {
                proposed[i] = staticPaths[i][nextIdx];
            }
        }

        std::vector<Position> next = current;
        std::unordered_set<Position, PositionHash> reserved;
        for (std::size_t i = 0; i < starts.size(); ++i) {
            reserved.insert(current[i]);
        }

        for (std::size_t i = 0; i < starts.size(); ++i) {
            Position want = proposed[i];
            Position stay = current[i];

            if (want == stay) {
                continue;
            }

            bool swapConflict = false;
            for (std::size_t j = 0; j < starts.size(); ++j) {
                if (i == j) {
                    continue;
                }
                if (proposed[j] == current[i] && current[j] == proposed[i]) {
                    swapConflict = true;
                    break;
                }
            }

            bool occupiedByHigherPriority = false;
            for (std::size_t j = 0; j < i; ++j) {
                if (next[j] == want) {
                    occupiedByHigherPriority = true;
                    break;
                }
            }

            if (!swapConflict && !occupiedByHigherPriority) {
                next[i] = want;
            }
        }

        current = next;
        for (std::size_t i = 0; i < starts.size(); ++i) {
            if (progress[i] + 1 < staticPaths[i].size() && staticPaths[i][progress[i] + 1] == current[i]) {
                ++progress[i];
            }
            timeline[i].push_back(current[i]);
        }
    }

    throw std::runtime_error("failed to produce collision-free multi-unit plan within maxSteps");
}
