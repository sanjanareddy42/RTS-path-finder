#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "grid_map.h"
#include "json_tilemap_io.h"
#include "pathfinder.h"

namespace {
struct CliOptions {
    std::string mapFile;
    bool hasStart = false;
    Position start{};
    bool hasTarget = false;
    Position target{};
    bool randomStart = false;
    bool randomTarget = false;
    unsigned int seed = 42;
    std::string exportFile;
};

void printUsage() {
    std::cout << "Usage:\n";
    std::cout << "  rts_pathfinder --map <path> [--start <row> <col>] [--target <row> <col>]\n";
    std::cout << "                 [--random-start] [--random-target] [--seed <n>] [--export <path>]\n";
}

CliOptions parseArgs(int argc, char** argv) {
    CliOptions options;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--map") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--map requires a file path");
            }
            options.mapFile = argv[++i];
        } else if (arg == "--start") {
            if (i + 2 >= argc) {
                throw std::runtime_error("--start requires row and col");
            }
            options.start = Position{std::stoi(argv[++i]), std::stoi(argv[++i])};
            options.hasStart = true;
        } else if (arg == "--target") {
            if (i + 2 >= argc) {
                throw std::runtime_error("--target requires row and col");
            }
            options.target = Position{std::stoi(argv[++i]), std::stoi(argv[++i])};
            options.hasTarget = true;
        } else if (arg == "--random-start") {
            options.randomStart = true;
        } else if (arg == "--random-target") {
            options.randomTarget = true;
        } else if (arg == "--seed") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--seed requires an integer");
            }
            options.seed = static_cast<unsigned int>(std::stoul(argv[++i]));
        } else if (arg == "--export") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--export requires a file path");
            }
            options.exportFile = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            std::exit(0);
        } else {
            throw std::runtime_error("unknown argument: " + arg);
        }
    }

    if (options.mapFile.empty()) {
        throw std::runtime_error("--map is required");
    }

    return options;
}

std::vector<Position> collectWalkable(const GridMap& map) {
    std::vector<Position> out;
    for (int r = 0; r < map.rows(); ++r) {
        for (int c = 0; c < map.cols(); ++c) {
            Position p{r, c};
            if (map.isWalkable(p)) {
                out.push_back(p);
            }
        }
    }
    return out;
}

Position randomPosition(const std::vector<Position>& candidates, std::mt19937& rng) {
    if (candidates.empty()) {
        throw std::runtime_error("no walkable cells available");
    }
    std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
    return candidates[dist(rng)];
}

void printPath(const std::vector<Position>& path) {
    std::cout << "Path length: " << path.size() << "\n";
    std::cout << "Path: [";
    for (std::size_t i = 0; i < path.size(); ++i) {
        std::cout << "(" << path[i].row << "," << path[i].col << ")";
        if (i + 1 < path.size()) {
            std::cout << ", ";
        }
    }
    std::cout << "]\n";
}
}

int main(int argc, char** argv) {
    try {
        CliOptions options = parseArgs(argc, argv);
        GridMap map = JsonTilemapIO::loadFromFile(options.mapFile);

        std::mt19937 rng(options.seed);
        std::vector<Position> walkable = collectWalkable(map);

        Position start;
        Position target;

        if (options.randomStart) {
            start = randomPosition(walkable, rng);
            map.setStart(start);
        } else if (options.hasStart) {
            start = options.start;
            map.setStart(start);
        } else if (map.start().has_value()) {
            start = map.start().value();
        } else {
            throw std::runtime_error("start position not provided and not found in map");
        }

        if (options.randomTarget) {
            do {
                target = randomPosition(walkable, rng);
            } while (target == start && walkable.size() > 1);
            map.setTarget(target);
        } else if (options.hasTarget) {
            target = options.target;
            map.setTarget(target);
        } else if (map.target().has_value()) {
            target = map.target().value();
        } else {
            throw std::runtime_error("target position not provided and not found in map");
        }

        Pathfinder solver;
        std::vector<Position> path = solver.findPath(map, start, target);

        std::cout << "Map: " << options.mapFile << "\n";
        std::cout << "Start: (" << start.row << "," << start.col << ")\n";
        std::cout << "Target: (" << target.row << "," << target.col << ")\n";

        if (path.empty()) {
            std::cout << "No path found.\n";
            return 2;
        }

        printPath(path);

        if (!options.exportFile.empty()) {
            JsonTilemapIO::writeToFile(options.exportFile, map);
            std::cout << "Exported map to: " << options.exportFile << "\n";
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        printUsage();
        return 1;
    }
}
