#include "game.hpp"

#include <algorithm>
#include <chrono>

SnakeGame::SnakeGame()
    : random_engine_(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {
    reset();
    state_ = GameState::MENU;
}

void SnakeGame::reset() {
    snake_.clear();

    const int start_x = GAME_WIDTH / 2;
    const int start_y = GAME_HEIGHT / 2;
    for (int i = 0; i < INITIAL_SNAKE_LENGTH; ++i) {
        snake_.push_back({start_x - i, start_y});
    }

    direction_ = Direction::RIGHT;
    pending_direction_ = Direction::RIGHT;
    score_ = 0;
    tick_interval_ms_ = INITIAL_TICK_INTERVAL_MS;
    placeFood();
}

void SnakeGame::start() {
    reset();
    state_ = GameState::RUNNING;
}

void SnakeGame::returnToMenu() {
    state_ = GameState::MENU;
}

void SnakeGame::togglePause() {
    if (state_ == GameState::RUNNING) {
        state_ = GameState::PAUSED;
    } else if (state_ == GameState::PAUSED) {
        state_ = GameState::RUNNING;
    }
}

void SnakeGame::changeDirection(Direction new_direction) {
    if (state_ != GameState::RUNNING && state_ != GameState::PAUSED) {
        return;
    }

    if (!isOpposite(direction_, new_direction)) {
        pending_direction_ = new_direction;
    }
}

void SnakeGame::update() {
    if (state_ != GameState::RUNNING || snake_.empty()) {
        return;
    }

    direction_ = pending_direction_;
    Point next_head = snake_.front();

    switch (direction_) {
        case Direction::UP:
            --next_head.y;
            break;
        case Direction::DOWN:
            ++next_head.y;
            break;
        case Direction::LEFT:
            --next_head.x;
            break;
        case Direction::RIGHT:
            ++next_head.x;
            break;
    }

    const bool ate_food = next_head == food_;
    if (hitsWall(next_head) || occupiesSnake(next_head, !ate_food)) {
        state_ = GameState::GAME_OVER;
        high_score_ = std::max(high_score_, score_);
        return;
    }

    snake_.push_front(next_head);

    if (ate_food) {
        score_ += FOOD_SCORE;
        high_score_ = std::max(high_score_, score_);
        tick_interval_ms_ = std::max(
            MIN_TICK_INTERVAL_MS,
            INITIAL_TICK_INTERVAL_MS - (score_ / FOOD_SCORE) * SPEED_UP_STEP_MS);
        placeFood();
    } else {
        snake_.pop_back();
    }
}

GameState SnakeGame::state() const {
    return state_;
}

const std::deque<Point>& SnakeGame::snake() const {
    return snake_;
}

const Point& SnakeGame::food() const {
    return food_;
}

int SnakeGame::score() const {
    return score_;
}

int SnakeGame::highScore() const {
    return high_score_;
}

int SnakeGame::tickIntervalMs() const {
    return tick_interval_ms_;
}

std::string SnakeGame::stateText() const {
    switch (state_) {
        case GameState::MENU:
            return "MENU";
        case GameState::RUNNING:
            return "RUNNING";
        case GameState::PAUSED:
            return "PAUSED";
        case GameState::GAME_OVER:
            return "GAME OVER";
    }
    return "UNKNOWN";
}

void SnakeGame::placeFood() {
    std::uniform_int_distribution<int> x_distribution(0, GAME_WIDTH - 1);
    std::uniform_int_distribution<int> y_distribution(0, GAME_HEIGHT - 1);

    do {
        food_ = {x_distribution(random_engine_), y_distribution(random_engine_)};
    } while (occupiesSnake(food_));
}

bool SnakeGame::occupiesSnake(const Point& point, bool ignore_tail) const {
    const std::size_t length = snake_.size();
    const std::size_t limit = ignore_tail && length > 0 ? length - 1 : length;

    for (std::size_t index = 0; index < limit; ++index) {
        if (snake_[index] == point) {
            return true;
        }
    }
    return false;
}

bool SnakeGame::hitsWall(const Point& point) const {
    return point.x < 0 || point.x >= GAME_WIDTH || point.y < 0 || point.y >= GAME_HEIGHT;
}

bool SnakeGame::isOpposite(Direction first, Direction second) const {
    return (first == Direction::UP && second == Direction::DOWN) ||
           (first == Direction::DOWN && second == Direction::UP) ||
           (first == Direction::LEFT && second == Direction::RIGHT) ||
           (first == Direction::RIGHT && second == Direction::LEFT);
}
