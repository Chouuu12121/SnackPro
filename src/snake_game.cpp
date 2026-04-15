#include "snake_game.h"

#include "save_system.h"

#include <conio.h>
#include <cstdlib>
#include <ctime>
#include <thread>

namespace {
constexpr double kFixedUpdateStepSec = 1.0 / 120.0;
constexpr size_t kMaxInputPerFrame = 64;
}

SnakeGame::SnakeGame()
    : highScore_(LoadHighScore()),
      renderer_(kScreenWidth, kScreenHeight) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    ResetNewGame();
    RefreshSlotPreviews();
    state_ = GameState::Menu;
    lastFrameAt_ = std::chrono::steady_clock::now();
}

void SnakeGame::Run() {
    while (running_) {
        const auto now = std::chrono::steady_clock::now();
        frameDeltaSec_ = std::chrono::duration<double>(now - lastFrameAt_).count();
        if (frameDeltaSec_ > 0.25) {
            frameDeltaSec_ = 0.25;
        }
        lastFrameAt_ = now;

        ProcessInput();
        Update();
        Render();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    SaveHighScore(highScore_);
}

void SnakeGame::ProcessInput() {
    const std::vector<int> keys = DrainInputBuffer();
    const std::vector<int> validatedKeys = FilterValidatedInputs(keys);

    latestKey_ = -1;
    for (int key : validatedKeys) {
        latestKey_ = key;
    }

    if (latestKey_ == -1) {
        if (invalidInputCount_ > 0 && state_ == GameState::Running) {
            statusText_ = "Ignored invalid input x" + std::to_string(invalidInputCount_) + ".";
        }
        invalidInputCount_ = 0;
        return;
    }

    invalidInputCount_ = 0;

    const int loadSlot = LoadSlotByKey(latestKey_);
    const int saveSlot = SaveSlotByKey(latestKey_);

    if (state_ == GameState::Menu) {
        if (latestKey_ == 'n' || latestKey_ == 'N') {
            ResetNewGame();
            TransitionTo(GameState::Running, "Game started.");
        } else if (loadSlot != -1) {
            if (LoadSlot(loadSlot)) {
                TransitionTo(GameState::Running, "Loaded slot " + std::to_string(loadSlot) + ".");
            } else {
                statusText_ = "Load slot " + std::to_string(loadSlot) + " failed (missing or corrupted).";
            }
        } else if (latestKey_ == 'q' || latestKey_ == 'Q') {
            TransitionTo(GameState::Exit, "Exiting game.");
        }
        return;
    }

    if (state_ == GameState::Paused) {
        if (latestKey_ == 'p' || latestKey_ == 'P') {
            TransitionTo(GameState::Running, "Resumed.");
            updateAccumulatorSec_ = 0.0;
            moveAccumulatorSec_ = 0.0;
        } else if (saveSlot != -1) {
            statusText_ = SaveSlot(saveSlot)
                ? "Saved to slot " + std::to_string(saveSlot) + "."
                : "Save slot " + std::to_string(saveSlot) + " failed.";
        } else if (loadSlot != -1) {
            if (LoadSlot(loadSlot)) {
                TransitionTo(GameState::Running, "Loaded slot " + std::to_string(loadSlot) + ".");
            } else {
                statusText_ = "Load slot " + std::to_string(loadSlot) + " failed (missing or corrupted).";
            }
        } else if (latestKey_ == 'n' || latestKey_ == 'N') {
            ResetNewGame();
            TransitionTo(GameState::Running, "New game started.");
        } else if (latestKey_ == 'q' || latestKey_ == 'Q') {
            TransitionTo(GameState::Exit, "Exiting game.");
        }
        return;
    }

    if (state_ == GameState::GameOver) {
        if (latestKey_ == 'r' || latestKey_ == 'R') {
            ResetNewGame();
            TransitionTo(GameState::Running, "Restarted.");
        } else if (loadSlot != -1) {
            if (LoadSlot(loadSlot)) {
                TransitionTo(GameState::Running, "Loaded slot " + std::to_string(loadSlot) + ".");
            } else {
                statusText_ = "Load slot " + std::to_string(loadSlot) + " failed (missing or corrupted).";
            }
        } else if (latestKey_ == 'q' || latestKey_ == 'Q') {
            TransitionTo(GameState::Exit, "Exiting game.");
        }
        return;
    }

    if (state_ == GameState::Running) {
        const Direction currentDirection = dir_;
        Direction nextDirection = ResolveLatestLegalDirection(currentDirection, validatedKeys);

        bool pauseRequested = false;
        bool quitRequested = false;
        int saveSlotRequested = -1;
        int loadSlotRequested = -1;

        for (int key : validatedKeys) {
            if (key == 'p' || key == 'P') {
                pauseRequested = true;
            }
            if (key == 'q' || key == 'Q') {
                quitRequested = true;
            }

            const int saveSlotInFrame = SaveSlotByKey(key);
            if (saveSlotInFrame != -1) {
                saveSlotRequested = saveSlotInFrame;
            }

            const int loadSlotInFrame = LoadSlotByKey(key);
            if (loadSlotInFrame != -1) {
                loadSlotRequested = loadSlotInFrame;
            }
        }

        dir_ = nextDirection;

        if (pauseRequested) {
            TransitionTo(GameState::Paused, "Paused.");
            return;
        }

        if (saveSlotRequested != -1) {
            statusText_ = SaveSlot(saveSlotRequested)
                ? "Saved to slot " + std::to_string(saveSlotRequested) + "."
                : "Save slot " + std::to_string(saveSlotRequested) + " failed.";
        }

        if (loadSlotRequested != -1) {
            if (LoadSlot(loadSlotRequested)) {
                statusText_ = "Loaded slot " + std::to_string(loadSlotRequested) + ".";
            } else {
                statusText_ = "Load slot " + std::to_string(loadSlotRequested) + " failed (missing or corrupted).";
            }
        }

        if (droppedInputCount_ > 0) {
            statusText_ = "Input flood protected: dropped " + std::to_string(droppedInputCount_) + " old keys.";
            droppedInputCount_ = 0;
        }

        if (quitRequested) {
            TransitionTo(GameState::Exit, "Exiting game.");
        }
    }
}

void SnakeGame::Update() {
    if (!running_) {
        return;
    }

    if (state_ != GameState::Running) {
        updateAccumulatorSec_ = 0.0;
        moveAccumulatorSec_ = 0.0;
        return;
    }

    updateAccumulatorSec_ += frameDeltaSec_;

    while (updateAccumulatorSec_ >= kFixedUpdateStepSec && state_ == GameState::Running) {
        updateAccumulatorSec_ -= kFixedUpdateStepSec;
        UpdateRunningFixed(kFixedUpdateStepSec);
    }
}

void SnakeGame::UpdateRunningFixed(double fixedStepSec) {
    UpdateSpeedByScore();
    moveAccumulatorSec_ += fixedStepSec;

    const double moveStepSec = CurrentStepSeconds();
    while (moveAccumulatorSec_ >= moveStepSec && state_ == GameState::Running) {
        moveAccumulatorSec_ -= moveStepSec;

        Point next = NextHead(snake_.front(), dir_);
        bool willGrow = (next.x == food_.x && next.y == food_.y);

        if (IsWallCollision(next) || IsSelfCollision(next, willGrow)) {
            if (score_ > highScore_) {
                highScore_ = score_;
                SaveHighScore(highScore_);
            }
            TransitionTo(GameState::GameOver, "Collision. Press R to restart or 1/2/3 to load.");
            break;
        }

        snake_.push_front(next);
        if (willGrow) {
            score_ += 10;
            if (score_ > highScore_) {
                highScore_ = score_;
                SaveHighScore(highScore_);
            }
            UpdateSpeedByScore();
            food_ = GenerateFood();
        } else {
            snake_.pop_back();
        }
    }
}

void SnakeGame::Render() {
    renderer_.Render(snake_, food_, score_, highScore_, speedMs_, state_, statusText_, slotPreviews_);
}

void SnakeGame::ResetNewGame() {
    snake_.clear();
    snake_.push_front({kWidth / 2, kHeight / 2});
    snake_.push_back({kWidth / 2 - 1, kHeight / 2});
    snake_.push_back({kWidth / 2 - 2, kHeight / 2});

    dir_ = Direction::Right;
    score_ = 0;
    speedMs_ = kInitialSpeedMs;
    updateAccumulatorSec_ = 0.0;
    moveAccumulatorSec_ = 0.0;
    food_ = GenerateFood();
    UpdateSpeedByScore();
}

void SnakeGame::RefreshSlotPreviews() {
    for (int i = 1; i <= kSaveSlotCount; ++i) {
        slotPreviews_[static_cast<size_t>(i - 1)] = GetSlotPreview(i);
    }
}

bool SnakeGame::LoadSlot(int slot) {
    SaveData data;
    if (!LoadGameFromSlot(slot, data)) {
        return false;
    }

    snake_ = data.snake;
    dir_ = data.dir;
    food_ = data.food;
    score_ = data.score;
    speedMs_ = data.speedMs;
    if (data.highScore > highScore_) {
        highScore_ = data.highScore;
    }

    UpdateSpeedByScore();
    updateAccumulatorSec_ = 0.0;
    moveAccumulatorSec_ = 0.0;
    RefreshSlotPreviews();
    return true;
}

bool SnakeGame::SaveSlot(int slot) {
    SaveData data;
    data.snake = snake_;
    data.dir = dir_;
    data.food = food_;
    data.score = score_;
    data.speedMs = speedMs_;
    data.highScore = highScore_;

    const bool ok = SaveGameToSlot(slot, data);
    if (ok) {
        RefreshSlotPreviews();
    }
    return ok;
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

Direction SnakeGame::ResolveLatestLegalDirection(Direction currentDirection, const std::vector<int>& keys) const {
    Direction nextDirection = currentDirection;

    for (int key : keys) {
        Direction inputDirection = currentDirection;
        if (!TryParseDirectionInput(key, inputDirection)) {
            continue;
        }
        if (IsOpposite(inputDirection, currentDirection)) {
            continue;
        }

        // Keep the latest legal direction in the same frame.
        nextDirection = inputDirection;
    }

    return nextDirection;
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

bool SnakeGame::IsOpposite(Direction dir1, Direction dir2) const {
    return (dir1 == Direction::Up && dir2 == Direction::Down) ||
           (dir1 == Direction::Down && dir2 == Direction::Up) ||
           (dir1 == Direction::Left && dir2 == Direction::Right) ||
           (dir1 == Direction::Right && dir2 == Direction::Left);
}

bool SnakeGame::IsWallCollision(const Point& next) const {
    return next.x < 0 || next.x >= kWidth || next.y < 0 || next.y >= kHeight;
}

bool SnakeGame::IsSelfCollision(const Point& next, bool willGrow) const {
    const size_t checkSize = willGrow ? snake_.size() : (snake_.empty() ? 0 : snake_.size() - 1);
    for (size_t i = 0; i < checkSize; ++i) {
        if (snake_[i].x == next.x && snake_[i].y == next.y) {
            return true;
        }
    }
    return false;
}

Point SnakeGame::NextHead(const Point& head, Direction dir) const {
    Point next = head;
    if (dir == Direction::Up) {
        --next.y;
    } else if (dir == Direction::Down) {
        ++next.y;
    } else if (dir == Direction::Left) {
        --next.x;
    } else {
        ++next.x;
    }
    return next;
}

Point SnakeGame::GenerateFood() const {
    Point food{};
    do {
        food.x = std::rand() % kWidth;
        food.y = std::rand() % kHeight;
    } while (OnSnake(food));
    return food;
}

bool SnakeGame::OnSnake(const Point& p) const {
    for (const auto& s : snake_) {
        if (s.x == p.x && s.y == p.y) {
            return true;
        }
    }
    return false;
}

void SnakeGame::UpdateSpeedByScore() {
    // Dynamic speed tiers by score: low / medium / high / very high.
    if (score_ < 30) {
        speedMs_ = 170;
    } else if (score_ < 80) {
        speedMs_ = 130;
    } else if (score_ < 150) {
        speedMs_ = 95;
    } else {
        speedMs_ = 75;
    }

    if (speedMs_ < kMinSpeedMs) {
        speedMs_ = kMinSpeedMs;
    }
}

double SnakeGame::CurrentStepSeconds() const {
    return static_cast<double>(speedMs_) / 1000.0;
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

bool SnakeGame::CanTransition(GameState from, GameState to) const {
    if (from == to) {
        return true;
    }

    if (from == GameState::Menu) {
        return to == GameState::Running || to == GameState::Exit;
    }
    if (from == GameState::Running) {
        return to == GameState::Paused || to == GameState::GameOver || to == GameState::Exit;
    }
    if (from == GameState::Paused) {
        return to == GameState::Running || to == GameState::Exit;
    }
    if (from == GameState::GameOver) {
        return to == GameState::Running || to == GameState::Exit;
    }
    if (from == GameState::Exit) {
        return false;
    }

    return false;
}

bool SnakeGame::TransitionTo(GameState to, const std::string& reason) {
    if (!CanTransition(state_, to)) {
        statusText_ = "Blocked transition " + std::to_string(static_cast<int>(state_)) +
                      " -> " + std::to_string(static_cast<int>(to));
        return false;
    }

    state_ = to;
    if (to == GameState::Exit) {
        running_ = false;
    }
    if (!reason.empty()) {
        statusText_ = reason;
    }
    return true;
}
