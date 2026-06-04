#include "game.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

using namespace ftxui;

namespace {

constexpr int SIDEBAR_WIDTH = 30;
constexpr int MENU_WIDTH = 78;
constexpr int LEVEL_SCORE_STEP = 50;

std::string progressBar(int value, int maximum, int width) {
    if (maximum <= 0 || width <= 0) {
        return "";
    }

    const int safe_value = std::max(0, std::min(value, maximum));
    const int filled = safe_value * width / maximum;
    return "[" + std::string(filled, '#') + std::string(width - filled, '-') + "]";
}

Element titleLine(const std::string& text_value, Color color_value) {
    return text(text_value) | center | bold | color(color_value);
}

Element infoRow(const std::string& label, const std::string& value, Color value_color) {
    return hbox({
        text(" " + label),
        filler(),
        text(value + " ") | bold | color(value_color),
    });
}

Element renderBoard(const SnakeGame& game) {
    Elements rows;
    rows.reserve(GAME_HEIGHT);

    for (int y = 0; y < GAME_HEIGHT; ++y) {
        Elements cells;
        cells.reserve(GAME_WIDTH);

        for (int x = 0; x < GAME_WIDTH; ++x) {
            const Point point{x, y};
            Element cell = text((x + y) % 2 == 0 ? "  " : " .") |
                           color(Color::Black) | bgcolor(Color::Black);

            if (point == game.food()) {
                cell = text("()") | color(Color::Red) | bgcolor(Color::Black) | bold;
            }

            const auto& snake = game.snake();
            for (std::size_t index = 0; index < snake.size(); ++index) {
                if (point == snake[index]) {
                    if (index == 0) {
                        cell = text("@@") | color(Color::Yellow) | bgcolor(Color::Black) | bold;
                    } else {
                        cell = text("[]") | color(Color::Green) | bgcolor(Color::Black) | bold;
                    }
                    break;
                }
            }

            cells.push_back(cell);
        }
        rows.push_back(hbox(std::move(cells)));
    }

    return vbox(std::move(rows)) | bgcolor(Color::Black) | border;
}

Element renderLogo() {
    return vbox({
        titleLine(R"(  _____ _   _    _    _  _______ )", Color::Green),
        titleLine(R"( / ____| \ | |  / \  | |/ / ____|)", Color::Green),
        titleLine(R"(| (___ |  \| | / _ \ | ' /|  _|  )", Color::Green),
        titleLine(R"( \___ \| . ` |/ ___ \| . \| |___ )", Color::Green),
        titleLine(R"( |_____/|_|\_/_/   \_\_|\_\_____|)", Color::Green),
    });
}

Element renderMenu() {
    const Element controls = vbox({
        text("  ENTER        Start a new game"),
        text("  Arrow / WASD Move the snake"),
        text("  P            Pause or resume"),
        text("  R            Restart instantly"),
        text("  M            Return to menu"),
        text("  Q / ESC      Quit"),
    });

    const Element tips = vbox({
        text("  Goal") | bold | color(Color::Yellow),
        text("  Eat the red food, grow longer and keep moving."),
        text("  Avoid walls and your own body."),
        text(""),
        text("  Scoring") | bold | color(Color::Cyan),
        text("  Each food item gives +10 points."),
        text("  The snake speeds up as your score increases."),
    });

    return vbox({
               renderLogo(),
               text(""),
               titleLine("FTXUI TERMINAL ARCADE", Color::Cyan),
               text("A polished C++ snake game powered by FTXUI") | center | dim,
               text(""),
               hbox({
                   vbox({
                       titleLine(" CONTROLS ", Color::Yellow),
                       separator(),
                       controls,
                   }) |
                       border | size(WIDTH, EQUAL, 34),
                   text("  "),
                   vbox({
                       titleLine(" HOW TO PLAY ", Color::Yellow),
                       separator(),
                       tips,
                   }) |
                       border | size(WIDTH, EQUAL, 38),
               }) |
                   center,
               text(""),
               text("  Press ENTER to start  ") | center | bold | color(Color::Black) |
                   bgcolor(Color::Green),
               text(""),
               text("Tip: use W A S D for a smoother keyboard experience") | center | dim,
           }) |
           border | size(WIDTH, EQUAL, MENU_WIDTH);
}

Element renderStatistics(const SnakeGame& game) {
    const int level = 1 + game.score() / LEVEL_SCORE_STEP;
    const int level_progress = game.score() % LEVEL_SCORE_STEP;
    const int foods_eaten = game.score() / FOOD_SCORE;
    const int max_speed_gain = INITIAL_TICK_INTERVAL_MS - MIN_TICK_INTERVAL_MS;
    const int speed_gain = INITIAL_TICK_INTERVAL_MS - game.tickIntervalMs();

    return vbox({
               titleLine(" SCOREBOARD ", Color::Yellow),
               separator(),
               infoRow("Score", std::to_string(game.score()), Color::Yellow),
               infoRow("High score", std::to_string(game.highScore()), Color::Cyan),
               infoRow("Level", std::to_string(level), Color::Green),
               infoRow("Snake length", std::to_string(game.snake().size()), Color::Green),
               infoRow("Food eaten", std::to_string(foods_eaten), Color::Red),
               text(""),
               text(" Level progress") | bold,
               text(" " + progressBar(level_progress, LEVEL_SCORE_STEP, 20)) |
                   color(Color::Green),
               text(" " + std::to_string(level_progress) + " / " +
                    std::to_string(LEVEL_SCORE_STEP) + " pts") |
                   dim,
               text(""),
               text(" Speed boost") | bold,
               text(" " + progressBar(speed_gain, max_speed_gain, 20)) |
                   color(Color::Cyan),
               text(" " + std::to_string(game.tickIntervalMs()) + " ms / tick") | dim,
           }) |
           border | size(WIDTH, EQUAL, SIDEBAR_WIDTH);
}

Element renderLegend() {
    return vbox({
               titleLine(" LEGEND ", Color::Yellow),
               separator(),
               hbox({text(" @@ ") | color(Color::Yellow) | bold, text("Snake head")}),
               hbox({text(" [] ") | color(Color::Green) | bold, text("Snake body")}),
               hbox({text(" () ") | color(Color::Red) | bold, text("Food")}),
           }) |
           border | size(WIDTH, EQUAL, SIDEBAR_WIDTH);
}

Element renderShortcuts() {
    return vbox({
               titleLine(" SHORTCUTS ", Color::Yellow),
               separator(),
               text(" WASD / Arrows   Move"),
               text(" P               Pause"),
               text(" R               Restart"),
               text(" M               Menu"),
               text(" Q / ESC         Quit"),
           }) |
           border | size(WIDTH, EQUAL, SIDEBAR_WIDTH);
}

Element renderStateNotice(const SnakeGame& game) {
    if (game.state() == GameState::PAUSED) {
        return vbox({
                   text("  GAME PAUSED  ") | center | bold | color(Color::Black) |
                       bgcolor(Color::Yellow),
                   text("Press P to continue") | center,
               }) |
               border;
    }

    if (game.state() == GameState::GAME_OVER) {
        return vbox({
                   text("  GAME OVER  ") | center | bold | color(Color::Black) |
                       bgcolor(Color::Red),
                   text("R: restart    M: menu    Q: quit") | center,
               }) |
               border;
    }

    return text("  RUNNING - Keep growing!  ") | center | bold | color(Color::Black) |
           bgcolor(Color::Green);
}

Element renderGame(const SnakeGame& game) {
    const Element sidebar = vbox({
        renderStatistics(game),
        renderLegend(),
        renderShortcuts(),
    });

    return vbox({
               hbox({
                   text("  FTXUI SNAKE  ") | bold | color(Color::Black) | bgcolor(Color::Green),
                   filler(),
                   text(" " + game.stateText() + " ") | bold | color(Color::Cyan),
               }),
               separator(),
               hbox({
                   vbox({
                       titleLine(" PLAY FIELD ", Color::Yellow),
                       renderBoard(game),
                   }),
                   text("  "),
                   sidebar,
               }),
               separator(),
               renderStateNotice(game),
           }) |
           border;
}

bool isCharacter(const Event& event, char lower, char upper) {
    return event == Event::Character(lower) || event == Event::Character(upper);
}

}  // namespace

int main() {
    SnakeGame game;
    auto screen = ScreenInteractive::Fullscreen();
    std::atomic<bool> running{true};
    std::atomic<int> tick_interval_ms{INITIAL_TICK_INTERVAL_MS};

    std::thread game_loop([&] {
        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(tick_interval_ms.load()));
            screen.PostEvent(Event::Custom);
        }
    });

    auto renderer = Renderer([&] {
        if (game.state() == GameState::MENU) {
            return renderMenu() | center;
        }
        return renderGame(game) | center;
    });

    auto component = renderer | CatchEvent([&](Event event) {
        if (event == Event::Custom) {
            game.update();
            tick_interval_ms.store(game.tickIntervalMs());
            return true;
        }

        if (event == Event::Escape || isCharacter(event, 'q', 'Q')) {
            running = false;
            screen.ExitLoopClosure()();
            return true;
        }

        if (event == Event::Return && game.state() == GameState::MENU) {
            game.start();
            tick_interval_ms.store(game.tickIntervalMs());
            return true;
        }

        if (isCharacter(event, 'r', 'R')) {
            game.start();
            tick_interval_ms.store(game.tickIntervalMs());
            return true;
        }

        if (isCharacter(event, 'm', 'M')) {
            game.returnToMenu();
            return true;
        }

        if (isCharacter(event, 'p', 'P')) {
            game.togglePause();
            return true;
        }

        if (event == Event::ArrowUp || isCharacter(event, 'w', 'W')) {
            game.changeDirection(::Direction::UP);
            return true;
        }
        if (event == Event::ArrowDown || isCharacter(event, 's', 'S')) {
            game.changeDirection(::Direction::DOWN);
            return true;
        }
        if (event == Event::ArrowLeft || isCharacter(event, 'a', 'A')) {
            game.changeDirection(::Direction::LEFT);
            return true;
        }
        if (event == Event::ArrowRight || isCharacter(event, 'd', 'D')) {
            game.changeDirection(::Direction::RIGHT);
            return true;
        }

        return false;
    });

    screen.Loop(component);
    running = false;
    if (game_loop.joinable()) {
        game_loop.join();
    }
    return 0;
}
