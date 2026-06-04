#ifndef GAME_HPP
#define GAME_HPP

#include <deque>
#include <random>
#include <string>

const int GAME_WIDTH = 42;
const int GAME_HEIGHT = 20;
const int INITIAL_SNAKE_LENGTH = 4;
const int FOOD_SCORE = 10;
const int INITIAL_TICK_INTERVAL_MS = 180;
const int MIN_TICK_INTERVAL_MS = 70;
const int SPEED_UP_STEP_MS = 8;

enum class GameState {
    MENU,
    RUNNING,
    PAUSED,
    GAME_OVER
};

enum class Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

struct Point {
    int x = 0;
    int y = 0;

    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

class SnakeGame {
public:
    SnakeGame();

    void reset();
    void start();
    void returnToMenu();
    void togglePause();
    void changeDirection(Direction new_direction);
    void update();

    GameState state() const;
    const std::deque<Point>& snake() const;
    const Point& food() const;
    int score() const;
    int highScore() const;
    int tickIntervalMs() const;
    std::string stateText() const;

private:
    void placeFood();
    bool occupiesSnake(const Point& point, bool ignore_tail = false) const;
    bool hitsWall(const Point& point) const;
    bool isOpposite(Direction first, Direction second) const;

    GameState state_ = GameState::MENU;
    Direction direction_ = Direction::RIGHT;
    Direction pending_direction_ = Direction::RIGHT;
    std::deque<Point> snake_;
    Point food_;
    int score_ = 0;
    int high_score_ = 0;
    int tick_interval_ms_ = INITIAL_TICK_INTERVAL_MS;
    std::mt19937 random_engine_;
};

#endif
