#pragma once

#include "GameTypes.h"
#include "../systems/RenderSystem.h"

#include <array>
#include <chrono>
#include <deque>
#include <string>
#include <vector>

class SnakeGame {
public:
    SnakeGame();
    void Run();

private:
    void ProcessInput();
    void Update();
    void UpdateRunningFixed(double fixedStepSec);
    void Render();
    void UpdateSpeedByScore();
    double CurrentStepSeconds() const;

    void ResetNewGame();
    void RefreshSlotPreviews();
    bool LoadSlot(int slot);
    bool SaveSlot(int slot);

    int ReadKeyNonBlocking() const;
    std::vector<int> DrainInputBuffer();
    std::vector<int> FilterValidatedInputs(const std::vector<int>& keys);
    Direction ResolveLatestLegalDirection(Direction currentDirection, const std::vector<int>& keys) const;
    int SaveSlotByKey(int key) const;
    int LoadSlotByKey(int key) const;
    bool IsValidatedInputKey(int key) const;

    bool IsOpposite(Direction dir1, Direction dir2) const;
    bool IsWallCollision(const Point& next) const;
    bool IsSelfCollision(const Point& next, bool willGrow) const;
    Point NextHead(const Point& head, Direction dir) const;
    Point GenerateFood() const;
    bool OnSnake(const Point& p) const;
    bool TryParseDirectionInput(int keyCode, Direction& outDirection) const;
    bool CanTransition(GameState from, GameState to) const;
    bool TransitionTo(GameState to, const std::string& reason = "");

    bool running_ = true;
    GameState state_ = GameState::Menu;
    std::string statusText_ = "Press N to start or 1/2/3 to load slot.";

    std::deque<Point> snake_;
    Direction dir_ = Direction::Right;
    Point food_{0, 0};
    int score_ = 0;
    int speedMs_ = kInitialSpeedMs;
    int highScore_ = 0;

    int latestKey_ = -1;
    int droppedInputCount_ = 0;
    int invalidInputCount_ = 0;
    double frameDeltaSec_ = 0.0;
    double updateAccumulatorSec_ = 0.0;
    double moveAccumulatorSec_ = 0.0;
    std::chrono::steady_clock::time_point lastFrameAt_;

    std::array<SlotPreview, kSaveSlotCount> slotPreviews_{};
    ConsoleRenderer renderer_;
};
