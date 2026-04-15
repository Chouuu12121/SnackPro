#include "save_system.h"

#include <ctime>
#include <fstream>
#include <regex>

namespace {

const char* kHighScoreFile = "highscore.txt";

int DirectionToInt(Direction dir) {
    if (dir == Direction::Up) {
        return 0;
    }
    if (dir == Direction::Down) {
        return 1;
    }
    if (dir == Direction::Left) {
        return 2;
    }
    return 3;
}

bool IntToDirection(int value, Direction& dir) {
    if (value == 0) {
        dir = Direction::Up;
        return true;
    }
    if (value == 1) {
        dir = Direction::Down;
        return true;
    }
    if (value == 2) {
        dir = Direction::Left;
        return true;
    }
    if (value == 3) {
        dir = Direction::Right;
        return true;
    }
    return false;
}

std::string CurrentTimestampString() {
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
    localtime_s(&localTm, &now);

    char buf[32]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &localTm);
    return std::string(buf);
}

bool ExtractIntField(const std::string& text, const std::string& key, int& outValue) {
    std::regex re("\\\"" + key + "\\\"\\s*:\\s*(-?\\d+)");
    std::smatch match;
    if (!std::regex_search(text, match, re)) {
        return false;
    }
    try {
        outValue = std::stoi(match[1].str());
    } catch (...) {
        return false;
    }
    return true;
}

bool ExtractStringField(const std::string& text, const std::string& key, std::string& outValue) {
    std::regex re("\\\"" + key + "\\\"\\s*:\\s*\\\"([^\\\"]*)\\\"");
    std::smatch match;
    if (!std::regex_search(text, match, re)) {
        return false;
    }
    outValue = match[1].str();
    return true;
}

bool ExtractFood(const std::string& text, Point& food) {
    std::regex re("\\\"food\\\"\\s*:\\s*\\{\\s*\\\"x\\\"\\s*:\\s*(-?\\d+)\\s*,\\s*\\\"y\\\"\\s*:\\s*(-?\\d+)\\s*\\}");
    std::smatch match;
    if (!std::regex_search(text, match, re)) {
        return false;
    }

    try {
        food.x = std::stoi(match[1].str());
        food.y = std::stoi(match[2].str());
    } catch (...) {
        return false;
    }
    return true;
}

bool ExtractSnake(const std::string& text, std::deque<Point>& outSnake) {
    const std::string marker = "\"snake\"";
    size_t markerPos = text.find(marker);
    if (markerPos == std::string::npos) {
        return false;
    }

    size_t openBracket = text.find('[', markerPos);
    if (openBracket == std::string::npos) {
        return false;
    }

    int depth = 0;
    size_t closeBracket = std::string::npos;
    for (size_t i = openBracket; i < text.size(); ++i) {
        if (text[i] == '[') {
            ++depth;
        } else if (text[i] == ']') {
            --depth;
            if (depth == 0) {
                closeBracket = i;
                break;
            }
        }
    }

    if (closeBracket == std::string::npos || closeBracket <= openBracket) {
        return false;
    }

    std::string snakeBlock = text.substr(openBracket + 1, closeBracket - openBracket - 1);
    std::regex pointRe("\\{\\s*\\\"x\\\"\\s*:\\s*(-?\\d+)\\s*,\\s*\\\"y\\\"\\s*:\\s*(-?\\d+)\\s*\\}");

    outSnake.clear();
    for (std::sregex_iterator it(snakeBlock.begin(), snakeBlock.end(), pointRe), end; it != end; ++it) {
        Point p{};
        try {
            p.x = std::stoi((*it)[1].str());
            p.y = std::stoi((*it)[2].str());
        } catch (...) {
            return false;
        }
        outSnake.push_back(p);
    }

    return !outSnake.empty();
}

bool IsPointOnSnake(const std::deque<Point>& snake, const Point& p) {
    for (const auto& s : snake) {
        if (s.x == p.x && s.y == p.y) {
            return true;
        }
    }
    return false;
}

}  // namespace

int LoadHighScore() {
    std::ifstream input(kHighScoreFile);
    int highScore = 0;
    if (input >> highScore && highScore >= 0) {
        return highScore;
    }
    return 0;
}

void SaveHighScore(int highScore) {
    std::ofstream output(kHighScoreFile, std::ios::trunc);
    if (output) {
        output << highScore;
    }
}

bool IsValidSlot(int slot) {
    return slot >= 1 && slot <= kSaveSlotCount;
}

std::string SaveFileForSlot(int slot) {
    return "save_slot" + std::to_string(slot) + ".json";
}

bool SaveGameToSlot(int slot, const SaveData& data) {
    if (!IsValidSlot(slot)) {
        return false;
    }

    std::ofstream output(SaveFileForSlot(slot), std::ios::trunc);
    if (!output) {
        return false;
    }

    output << "{\n";
    output << "  \"version\": 1,\n";
    output << "  \"score\": " << data.score << ",\n";
    output << "  \"highScore\": " << data.highScore << ",\n";
    output << "  \"speedMs\": " << data.speedMs << ",\n";
    output << "  \"direction\": " << DirectionToInt(data.dir) << ",\n";
    output << "  \"savedAt\": \"" << CurrentTimestampString() << "\",\n";
    output << "  \"food\": { \"x\": " << data.food.x << ", \"y\": " << data.food.y << " },\n";
    output << "  \"snake\": [\n";

    for (size_t i = 0; i < data.snake.size(); ++i) {
        output << "    { \"x\": " << data.snake[i].x << ", \"y\": " << data.snake[i].y << " }";
        if (i + 1 < data.snake.size()) {
            output << ",";
        }
        output << "\n";
    }

    output << "  ]\n";
    output << "}\n";

    return output.good();
}

bool LoadGameFromSlot(int slot, SaveData& data) {
    if (!IsValidSlot(slot)) {
        return false;
    }

    std::ifstream input(SaveFileForSlot(slot));
    if (!input) {
        return false;
    }

    std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (text.find("\"version\"") == std::string::npos) {
        return false;
    }

    int scoreValue = 0;
    int highScoreValue = 0;
    int speedValue = 0;
    int dirValue = 0;
    if (!ExtractIntField(text, "score", scoreValue) ||
        !ExtractIntField(text, "highScore", highScoreValue) ||
        !ExtractIntField(text, "speedMs", speedValue) ||
        !ExtractIntField(text, "direction", dirValue)) {
        return false;
    }

    Point loadedFood{};
    if (!ExtractFood(text, loadedFood)) {
        return false;
    }

    std::deque<Point> loadedSnake;
    if (!ExtractSnake(text, loadedSnake)) {
        return false;
    }
    if (loadedSnake.size() > static_cast<size_t>(kWidth * kHeight)) {
        return false;
    }

    Direction loadedDir = Direction::Right;
    if (!IntToDirection(dirValue, loadedDir)) {
        return false;
    }

    if (loadedFood.x < 0 || loadedFood.x >= kWidth || loadedFood.y < 0 || loadedFood.y >= kHeight) {
        return false;
    }

    for (const auto& p : loadedSnake) {
        if (p.x < 0 || p.x >= kWidth || p.y < 0 || p.y >= kHeight) {
            return false;
        }
    }

    for (size_t i = 0; i < loadedSnake.size(); ++i) {
        for (size_t j = i + 1; j < loadedSnake.size(); ++j) {
            if (loadedSnake[i].x == loadedSnake[j].x && loadedSnake[i].y == loadedSnake[j].y) {
                return false;
            }
        }
    }

    if (IsPointOnSnake(loadedSnake, loadedFood)) {
        return false;
    }

    if (scoreValue < 0 || highScoreValue < 0 || speedValue < kMinSpeedMs || speedValue > 1000) {
        return false;
    }

    data.snake = loadedSnake;
    data.dir = loadedDir;
    data.food = loadedFood;
    data.score = scoreValue;
    data.speedMs = speedValue;
    data.highScore = (scoreValue > highScoreValue) ? scoreValue : highScoreValue;
    SaveHighScore(data.highScore);

    return true;
}

SlotPreview GetSlotPreview(int slot) {
    SlotPreview preview;
    if (!IsValidSlot(slot)) {
        return preview;
    }

    std::ifstream input(SaveFileForSlot(slot));
    if (!input) {
        return preview;
    }

    std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());

    int score = 0;
    std::deque<Point> snake;
    if (!ExtractIntField(text, "score", score) || !ExtractSnake(text, snake)) {
        return preview;
    }

    std::string savedAt = "-";
    ExtractStringField(text, "savedAt", savedAt);

    preview.exists = true;
    preview.score = score;
    preview.length = static_cast<int>(snake.size());
    preview.savedAt = savedAt;
    return preview;
}
