#include "../core/GameLoop.h"

#include "../persistence/SaveSystem.h"

namespace {
constexpr double kFixedUpdateStepSec = 1.0 / 120.0;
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

void SnakeGame::UpdateSpeedByScore() {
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
