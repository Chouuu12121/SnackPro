#include "GameLoop.h"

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
