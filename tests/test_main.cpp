#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "grid_map.h"
#include "json_tilemap_io.h"
#include "multi_unit_planner.h"
#include "pathfinder.h"

namespace {
void assertTrue(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error(msg);
    }
}

void assertAdjacentPath(const std::vector<Position>& path) {
    for (std::size_t i = 1; i < path.size(); ++i) {
        int dr = std::abs(path[i].row - path[i - 1].row);
        int dc = std::abs(path[i].col - path[i - 1].col);
        assertTrue(dr + dc == 1, "path has non-4-neighbor move");
    }
}

void testAStarFindsPath() {
    GridMap map(6, 6);
    map.setStart({0, 0});
    map.setTarget({5, 5});

    map.setCell({1, 0}, CellType::Elevated);
    map.setCell({1, 1}, CellType::Elevated);
    map.setCell({1, 2}, CellType::Elevated);
    map.setCell({2, 2}, CellType::Elevated);
    map.setCell({3, 2}, CellType::Elevated);

    Pathfinder solver;
    std::vector<Position> path = solver.findPath(map, map.start().value(), map.target().value());

    assertTrue(!path.empty(), "expected a non-empty path");
    assertTrue(path.front() == map.start().value(), "path must start at start position");
    assertTrue(path.back() == map.target().value(), "path must end at target position");
    assertAdjacentPath(path);
}

void testAStarNoPath() {
    GridMap map(4, 4);
    map.setStart({0, 0});
    map.setTarget({3, 3});

    for (int r = 0; r < 4; ++r) {
        map.setCell({r, 1}, CellType::Elevated);
    }

    Pathfinder solver;
    std::vector<Position> path = solver.findPath(map, map.start().value(), map.target().value());
    assertTrue(path.empty(), "expected no path");
}

std::filesystem::path writeTempJson(const std::string& body) {
    auto temp = std::filesystem::temp_directory_path() / "rts_pathfinder_test_map.json";
    std::ofstream out(temp.string());
    out << body;
    out.close();
    return temp;
}

void testJsonLoad() {
    std::string json = R"({
  "width": 4,
  "height": 4,
  "layers": [
    {
      "name": "Tile Layer 1",
      "data": [
        0, -1, -1, -1,
        3,  3, -1, -1,
       -1, -1, -1, -1,
       -1, -1, -1, 8
      ]
    }
  ]
})";

    auto path = writeTempJson(json);
    GridMap map = JsonTilemapIO::loadFromFile(path.string());

    assertTrue(map.rows() == 4 && map.cols() == 4, "incorrect dimensions");
    assertTrue(map.start().has_value(), "missing start");
    assertTrue(map.target().has_value(), "missing target");
    assertTrue(map.start().value() == Position{0, 0}, "unexpected start");
    assertTrue(map.target().value() == Position{3, 3}, "unexpected target");
    assertTrue(map.cellAt({1, 0}) == CellType::Elevated, "expected elevated cell");
    assertTrue(map.isWalkable({0, 1}), "expected walkable cell");
}

void testJsonWriteRoundTrip() {
    GridMap map(5, 5);
    map.setCell({2, 2}, CellType::Elevated);
    map.setCell({1, 3}, CellType::Elevated);
    map.setStart({0, 0});
    map.setTarget({4, 4});

    auto outPath = std::filesystem::temp_directory_path() / "rts_pathfinder_roundtrip.json";
    JsonTilemapIO::writeToFile(outPath.string(), map);

    GridMap loaded = JsonTilemapIO::loadFromFile(outPath.string());
    assertTrue(loaded.rows() == 5 && loaded.cols() == 5, "roundtrip dimensions mismatch");
    assertTrue(loaded.start().value() == Position{0, 0}, "roundtrip start mismatch");
    assertTrue(loaded.target().value() == Position{4, 4}, "roundtrip target mismatch");
    assertTrue(loaded.cellAt({2, 2}) == CellType::Elevated, "roundtrip elevated mismatch");
    assertTrue(loaded.cellAt({1, 3}) == CellType::Elevated, "roundtrip elevated mismatch");
}

void testMultiUnitPlannerAvoidsCollisions() {
    GridMap map(5, 5);

    std::vector<Position> starts{{0, 0}, {0, 4}};
    std::vector<Position> targets{{4, 4}, {4, 0}};

    MultiUnitPlanner planner;
    std::vector<std::vector<Position>> timeline = planner.plan(map, starts, targets, 128);

    assertTrue(timeline.size() == 2, "unexpected timeline size");
    assertTrue(timeline[0].back() == targets[0], "unit 0 did not reach target");
    assertTrue(timeline[1].back() == targets[1], "unit 1 did not reach target");

    std::size_t ticks = std::min(timeline[0].size(), timeline[1].size());
    for (std::size_t t = 0; t < ticks; ++t) {
        assertTrue(timeline[0][t] != timeline[1][t], "cell collision detected");
        if (t + 1 < ticks) {
            bool swap = timeline[0][t] == timeline[1][t + 1] && timeline[1][t] == timeline[0][t + 1];
            assertTrue(!swap, "swap collision detected");
        }
    }
}
}

int main() {
    int passed = 0;
    int failed = 0;

    auto run = [&](const std::string& name, void (*fn)()) {
        try {
            fn();
            ++passed;
            std::cout << "[PASS] " << name << "\n";
        } catch (const std::exception& ex) {
            ++failed;
            std::cout << "[FAIL] " << name << " -> " << ex.what() << "\n";
        }
    };

    run("A* finds valid path", testAStarFindsPath);
    run("A* returns empty when blocked", testAStarNoPath);
    run("JSON load parses dimensions and markers", testJsonLoad);
    run("JSON write/load round-trip", testJsonWriteRoundTrip);
    run("Multi-unit planner avoids collisions", testMultiUnitPlannerAvoidsCollisions);

    std::cout << "Passed: " << passed << " Failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
