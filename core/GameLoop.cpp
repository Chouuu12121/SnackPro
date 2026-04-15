#include "GameLoop.h"

#include "../persistence/SaveSystem.h"

#include <cstdlib>
#include <ctime>
#include <thread>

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
