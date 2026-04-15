#include "RenderSystem.h"

#include <cstddef>

namespace {
int DifficultyLevelFromSpeed(int speedMs) {
    if (speedMs <= 75) {
        return 4;
    }
    if (speedMs <= 95) {
        return 3;
    }
    if (speedMs <= 130) {
        return 2;
    }
    return 1;
}
}

ConsoleRenderer::ConsoleRenderer(int width, int height)
    : width_(width), height_(height), originalOut_(GetStdHandle(STD_OUTPUT_HANDLE)) {
    buffers_[0] = CreateConsoleScreenBuffer(
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        CONSOLE_TEXTMODE_BUFFER,
        nullptr);
    buffers_[1] = CreateConsoleScreenBuffer(
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        CONSOLE_TEXTMODE_BUFFER,
        nullptr);

    COORD size = {static_cast<SHORT>(width_), static_cast<SHORT>(height_)};
    SMALL_RECT rect = {0, 0, static_cast<SHORT>(width_ - 1), static_cast<SHORT>(height_ - 1)};

    for (HANDLE h : buffers_) {
        SetConsoleScreenBufferSize(h, size);
        SetConsoleWindowInfo(h, TRUE, &rect);

        CONSOLE_CURSOR_INFO cursor{};
        cursor.bVisible = FALSE;
        cursor.dwSize = 1;
        SetConsoleCursorInfo(h, &cursor);
    }

    frame_[0].resize(static_cast<size_t>(width_ * height_));
    frame_[1].resize(static_cast<size_t>(width_ * height_));

    SetConsoleActiveScreenBuffer(buffers_[frontIndex_]);
}

ConsoleRenderer::~ConsoleRenderer() {
    SetConsoleActiveScreenBuffer(originalOut_);
    CloseHandle(buffers_[0]);
    CloseHandle(buffers_[1]);
}

void ConsoleRenderer::Clear(WORD attr) {
    auto& back = frame_[backIndex_];
    for (auto& cell : back) {
        cell.Char.AsciiChar = ' ';
        cell.Attributes = attr;
    }
}

void ConsoleRenderer::DrawChar(int x, int y, char ch, WORD attr) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        return;
    }
    auto& back = frame_[backIndex_];
    auto idx = static_cast<size_t>(y * width_ + x);
    back[idx].Char.AsciiChar = ch;
    back[idx].Attributes = attr;
}

void ConsoleRenderer::DrawText(int x, int y, const std::string& text, WORD attr) {
    for (size_t i = 0; i < text.size(); ++i) {
        DrawChar(x + static_cast<int>(i), y, text[i], attr);
    }
}

void ConsoleRenderer::Present() {
    COORD bufSize = {static_cast<SHORT>(width_), static_cast<SHORT>(height_)};
    COORD bufCoord = {0, 0};
    SMALL_RECT rect = {0, 0, static_cast<SHORT>(width_ - 1), static_cast<SHORT>(height_ - 1)};

    WriteConsoleOutputA(buffers_[backIndex_], frame_[backIndex_].data(), bufSize, bufCoord, &rect);
    SetConsoleActiveScreenBuffer(buffers_[backIndex_]);

    frontIndex_ = backIndex_;
    backIndex_ = 1 - backIndex_;
}

std::string ConsoleRenderer::StateName(GameState state) const {
    if (state == GameState::Menu) {
        return "Menu";
    }
    if (state == GameState::Running) {
        return "Running";
    }
    if (state == GameState::Paused) {
        return "Paused";
    }
    if (state == GameState::GameOver) {
        return "GameOver";
    }
    return "Exit";
}

std::string ConsoleRenderer::ControlsText(GameState state) const {
    if (state == GameState::Menu) {
        return "N New | 1/2/3 Load Slot | Q Quit";
    }
    if (state == GameState::Running) {
        return "Move | P Pause | Z/X/C Save1-3 | 1/2/3 Load | Q";
    }
    if (state == GameState::Paused) {
        return "P Resume | Z/X/C Save1-3 | 1/2/3 Load | N New | Q";
    }
    if (state == GameState::GameOver) {
        return "R Restart | 1/2/3 Load Slot | Q Quit";
    }
    return "";
}

void ConsoleRenderer::Render(
    const std::deque<Point>& snake,
    const Point& food,
    int score,
    int highScore,
    int speedMs,
    GameState state,
    const std::string& statusText,
    const std::array<SlotPreview, kSaveSlotCount>& slotPreviews) {
    Clear();

    const WORD borderColor = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    const WORD foodColor = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    const WORD headColor = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    const WORD bodyColor = FOREGROUND_GREEN;
    const WORD textColor = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    const WORD warnColor = FOREGROUND_RED | FOREGROUND_INTENSITY | FOREGROUND_GREEN;
    const WORD titleColor = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_RED | FOREGROUND_INTENSITY;

    const char kCorner = '+';
    const char kHorizontal = '=';
    const char kVertical = '|';
    const char kHead = 'O';
    const char kBody = 'o';
    const char kFood = '$';

    const int boardInnerWidth = kWidth * 2;

    DrawChar(0, 0, kCorner, borderColor);
    DrawChar(boardInnerWidth + 1, 0, kCorner, borderColor);
    for (int x = 1; x <= boardInnerWidth; ++x) {
        DrawChar(x, 0, kHorizontal, borderColor);
    }

    for (int y = 1; y <= kHeight; ++y) {
        DrawChar(0, y, kVertical, borderColor);
        DrawChar(boardInnerWidth + 1, y, kVertical, borderColor);
    }

    DrawChar(0, kHeight + 1, kCorner, borderColor);
    DrawChar(boardInnerWidth + 1, kHeight + 1, kCorner, borderColor);
    for (int x = 1; x <= boardInnerWidth; ++x) {
        DrawChar(x, kHeight + 1, kHorizontal, borderColor);
    }

    for (size_t i = 0; i < snake.size(); ++i) {
        const Point& p = snake[i];
        const char ch = (i == 0) ? kHead : kBody;
        const WORD color = (i == 0) ? headColor : bodyColor;
        const int drawX = p.x * 2 + 1;
        DrawChar(drawX, p.y + 1, ch, color);
        DrawChar(drawX + 1, p.y + 1, ' ', color);
    }

    const int foodDrawX = food.x * 2 + 1;
    DrawChar(foodDrawX, food.y + 1, kFood, foodColor);
    DrawChar(foodDrawX + 1, food.y + 1, ' ', foodColor);
    DrawText(0, kHeight + 2, "[ SNAKE CONSOLE - ASCII UI ]", titleColor);
    DrawText(
        0,
        kHeight + 3,
        "Score: " + std::to_string(score) +
            "   High: " + std::to_string(highScore) +
            "   Speed: " + std::to_string(speedMs) + "ms" +
            "   Level: " + std::to_string(DifficultyLevelFromSpeed(speedMs)),
        textColor);
    DrawText(0, kHeight + 4, ControlsText(state), textColor);
    DrawText(0, kHeight + 5, "State: " + StateName(state) + " | " + statusText, warnColor);

    if (state == GameState::Menu) {
        for (int i = 0; i < kSaveSlotCount; ++i) {
            const SlotPreview& p = slotPreviews[static_cast<size_t>(i)];
            std::string line = "Slot " + std::to_string(i + 1) + ": ";
            if (!p.exists) {
                line += "(empty)";
            } else {
                line += "Score=" + std::to_string(p.score) +
                        " Len=" + std::to_string(p.length) +
                        " Time=" + p.savedAt;
            }
            DrawText(0, kHeight + 6 + i, line, textColor);
        }
    }

    Present();
}
