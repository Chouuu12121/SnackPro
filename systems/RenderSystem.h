#pragma once

#include "../core/GameTypes.h"

#include <array>
#include <deque>
#include <string>
#include <vector>
#include <windows.h>

class ConsoleRenderer {
public:
    ConsoleRenderer(int width, int height);
    ~ConsoleRenderer();

    void Render(
        const std::deque<Point>& snake,
        const Point& food,
        int score,
        int highScore,
        int speedMs,
        GameState state,
        const std::string& statusText,
        const std::array<SlotPreview, kSaveSlotCount>& slotPreviews);

private:
    void Clear(WORD attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    void DrawChar(int x, int y, char ch, WORD attr);
    void DrawText(int x, int y, const std::string& text, WORD attr);
    void Present();
    std::string StateName(GameState state) const;
    std::string ControlsText(GameState state) const;

    int width_;
    int height_;
    HANDLE originalOut_;
    HANDLE buffers_[2]{};
    std::vector<CHAR_INFO> frame_[2];
    int frontIndex_ = 0;
    int backIndex_ = 1;
};
