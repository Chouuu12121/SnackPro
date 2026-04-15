#pragma once

#include <deque>
#include <string>

struct Point {
    int x;
    int y;
};

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

enum class GameState {
    Menu,
    Running,
    Paused,
    GameOver,
    Exit
};

struct SlotPreview {
    bool exists = false;
    int score = 0;
    int length = 0;
    std::string savedAt = "-";
};

struct SaveData {
    std::deque<Point> snake;
    Direction dir = Direction::Right;
    Point food{0, 0};
    int score = 0;
    int speedMs = 160;
    int highScore = 0;
};

constexpr int kWidth = 30;
constexpr int kHeight = 20;
constexpr int kInitialSpeedMs = 160;
constexpr int kMinSpeedMs = 70;
constexpr int kScreenWidth = 72;
constexpr int kScreenHeight = kHeight + 9;
constexpr int kSaveSlotCount = 3;
