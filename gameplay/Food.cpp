#include "../core/GameLoop.h"

#include <cstdlib>

Point SnakeGame::GenerateFood() const {
    Point food{};
    do {
        food.x = std::rand() % kWidth;
        food.y = std::rand() % kHeight;
    } while (OnSnake(food));
    return food;
}
