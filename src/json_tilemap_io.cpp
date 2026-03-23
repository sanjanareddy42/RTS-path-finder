#include "json_tilemap_io.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int extractIntField(const std::string& json, const std::string& key) {
    std::string token = "\"" + key + "\"";
    std::size_t keyPos = json.find(token);
    if (keyPos == std::string::npos) {
        throw std::runtime_error("missing key: " + key);
    }

    std::size_t colonPos = json.find(':', keyPos + token.size());
    if (colonPos == std::string::npos) {
        throw std::runtime_error("malformed json near key: " + key);
    }

    std::size_t pos = colonPos + 1;
    while (pos < json.size() && std::isspace(static_cast<unsigned char>(json[pos]))) {
        ++pos;
    }

    bool negative = false;
    if (pos < json.size() && json[pos] == '-') {
        negative = true;
        ++pos;
    }

    if (pos >= json.size() || !std::isdigit(static_cast<unsigned char>(json[pos]))) {
        throw std::runtime_error("invalid numeric value for key: " + key);
    }

    int value = 0;
    while (pos < json.size() && std::isdigit(static_cast<unsigned char>(json[pos]))) {
        value = value * 10 + (json[pos] - '0');
        ++pos;
    }

    return negative ? -value : value;
}

std::string extractFirstLayerDataArray(const std::string& json) {
    std::size_t layersPos = json.find("\"layers\"");
    if (layersPos == std::string::npos) {
        throw std::runtime_error("missing layers field");
    }

    std::size_t dataPos = json.find("\"data\"", layersPos);
    if (dataPos == std::string::npos) {
        throw std::runtime_error("missing layers[0].data field");
    }

    std::size_t bracketStart = json.find('[', dataPos);
    if (bracketStart == std::string::npos) {
        throw std::runtime_error("missing data array");
    }

    int depth = 0;
    std::size_t bracketEnd = std::string::npos;
    for (std::size_t i = bracketStart; i < json.size(); ++i) {
        if (json[i] == '[') {
            ++depth;
        } else if (json[i] == ']') {
            --depth;
            if (depth == 0) {
                bracketEnd = i;
                break;
            }
        }
    }

    if (bracketEnd == std::string::npos || bracketEnd <= bracketStart) {
        throw std::runtime_error("unterminated data array");
    }

    return json.substr(bracketStart + 1, bracketEnd - bracketStart - 1);
}

std::vector<int> parseIntArray(const std::string& arrayBody) {
    std::vector<int> values;
    std::size_t i = 0;

    while (i < arrayBody.size()) {
        while (i < arrayBody.size() && (std::isspace(static_cast<unsigned char>(arrayBody[i])) || arrayBody[i] == ',')) {
            ++i;
        }
        if (i >= arrayBody.size()) {
            break;
        }

        bool negative = false;
        if (arrayBody[i] == '-') {
            negative = true;
            ++i;
        }

        if (i >= arrayBody.size() || !std::isdigit(static_cast<unsigned char>(arrayBody[i]))) {
            throw std::runtime_error("invalid integer in data array");
        }

        int value = 0;
        while (i < arrayBody.size() && std::isdigit(static_cast<unsigned char>(arrayBody[i]))) {
            value = value * 10 + (arrayBody[i] - '0');
            ++i;
        }

        values.push_back(negative ? -value : value);
    }

    return values;
}

std::string readWholeFile(const std::string& filePath) {
    std::ifstream in(filePath);
    if (!in) {
        throw std::runtime_error("failed to open file: " + filePath);
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}
}

GridMap JsonTilemapIO::loadFromFile(const std::string& filePath) {
    std::string json = readWholeFile(filePath);

    int width = extractIntField(json, "width");
    int height = extractIntField(json, "height");
    if (width <= 0 || height <= 0) {
        throw std::runtime_error("invalid width or height");
    }

    std::string dataArray = extractFirstLayerDataArray(json);
    std::vector<int> values = parseIntArray(dataArray);

    const std::size_t expected = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (values.size() != expected) {
        throw std::runtime_error("layers[0].data length does not match width*height");
    }

    GridMap map(height, width);
    for (int r = 0; r < height; ++r) {
        for (int c = 0; c < width; ++c) {
            std::size_t idx = static_cast<std::size_t>(r) * static_cast<std::size_t>(width) + static_cast<std::size_t>(c);
            int value = values[idx];
            Position p{r, c};

            if (value == 3) {
                map.setCell(p, CellType::Elevated);
            } else {
                map.setCell(p, CellType::Ground);
            }

            if (value == 0) {
                map.setStart(p);
            } else if (value == 8) {
                map.setTarget(p);
            }
        }
    }

    return map;
}

void JsonTilemapIO::writeToFile(const std::string& filePath, const GridMap& map) {
    std::ofstream out(filePath);
    if (!out) {
        throw std::runtime_error("failed to open output file: " + filePath);
    }

    out << "{\n";
    out << "  \"width\": " << map.cols() << ",\n";
    out << "  \"height\": " << map.rows() << ",\n";
    out << "  \"layers\": [\n";
    out << "    {\n";
    out << "      \"name\": \"Tile Layer 1\",\n";
    out << "      \"data\": [\n";

    std::vector<int> values;
    values.reserve(static_cast<std::size_t>(map.rows()) * static_cast<std::size_t>(map.cols()));
    for (int r = 0; r < map.rows(); ++r) {
        for (int c = 0; c < map.cols(); ++c) {
            Position p{r, c};
            int value = (map.cellAt(p) == CellType::Elevated) ? 3 : -1;

            if (map.start().has_value() && p == map.start().value()) {
                value = 0;
            }
            if (map.target().has_value() && p == map.target().value()) {
                value = 8;
            }

            values.push_back(value);
        }
    }

    for (std::size_t i = 0; i < values.size(); ++i) {
        out << "        " << values[i];
        if (i + 1 < values.size()) {
            out << ",";
        }
        out << "\n";
    }

    out << "      ]\n";
    out << "    }\n";
    out << "  ]\n";
    out << "}\n";
}
