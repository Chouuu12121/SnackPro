#include "../core/GameLoop.h"

#include <conio.h>

namespace {
constexpr size_t kMaxInputPerFrame = 64;
}

int SnakeGame::ReadKeyNonBlocking() const {
    if (!_kbhit()) {
        return -1;
    }

    int ch = _getch();
    if (ch == 0 || ch == 224) {
        return 1000 + _getch();
    }
    return ch;
}

std::vector<int> SnakeGame::DrainInputBuffer() {
    std::vector<int> keys;
    droppedInputCount_ = 0;
    while (_kbhit()) {
        const int key = ReadKeyNonBlocking();
        if (keys.size() >= kMaxInputPerFrame) {
            keys.erase(keys.begin());
            ++droppedInputCount_;
        }
        keys.push_back(key);
    }
    return keys;
}

std::vector<int> SnakeGame::FilterValidatedInputs(const std::vector<int>& keys) {
    std::vector<int> validated;
    validated.reserve(keys.size());
    invalidInputCount_ = 0;

    for (int key : keys) {
        if (IsValidatedInputKey(key)) {
            validated.push_back(key);
        } else {
            ++invalidInputCount_;
        }
    }
    return validated;
}

int SnakeGame::SaveSlotByKey(int key) const {
    if (key == 'z' || key == 'Z') {
        return 1;
    }
    if (key == 'x' || key == 'X') {
        return 2;
    }
    if (key == 'c' || key == 'C') {
        return 3;
    }
    return -1;
}

int SnakeGame::LoadSlotByKey(int key) const {
    if (key == '1') {
        return 1;
    }
    if (key == '2') {
        return 2;
    }
    if (key == '3') {
        return 3;
    }
    return -1;
}

bool SnakeGame::IsValidatedInputKey(int key) const {
    Direction parsed = Direction::Up;
    if (TryParseDirectionInput(key, parsed)) {
        return true;
    }

    if (key == 'p' || key == 'P' ||
        key == 'q' || key == 'Q' ||
        key == 'n' || key == 'N' ||
        key == 'r' || key == 'R') {
        return true;
    }

    return SaveSlotByKey(key) != -1 || LoadSlotByKey(key) != -1;
}

bool SnakeGame::TryParseDirectionInput(int keyCode, Direction& outDirection) const {
    if (keyCode == 'w' || keyCode == 'W' || keyCode == 1072) {
        outDirection = Direction::Up;
        return true;
    }
    if (keyCode == 's' || keyCode == 'S' || keyCode == 1080) {
        outDirection = Direction::Down;
        return true;
    }
    if (keyCode == 'a' || keyCode == 'A' || keyCode == 1075) {
        outDirection = Direction::Left;
        return true;
    }
    if (keyCode == 'd' || keyCode == 'D' || keyCode == 1077) {
        outDirection = Direction::Right;
        return true;
    }
    return false;
}
