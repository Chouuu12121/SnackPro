#include "../core/GameLoop.h"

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

        nextDirection = inputDirection;
    }

    return nextDirection;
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

bool SnakeGame::OnSnake(const Point& p) const {
    for (const auto& s : snake_) {
        if (s.x == p.x && s.y == p.y) {
            return true;
        }
    }
    return false;
}
