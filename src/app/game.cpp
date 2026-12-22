#include <iostream> // Library for input output features
#include <array> // Library for dynamic arrays
#include <cmath>
#include <optional>
#include <string>

#include <SFML/Graphics.hpp> // SFML library

// Game logic
#include <board.hpp>
#include <ai.hpp>

// Font bytes compiled into the executable
#include <embedded_assets.hpp>

using namespace std;
using namespace sf;

namespace {

// Marks are pixel art rather than geometric shapes: every '#' is one square of
// sprite_unit pixels, which keeps the chunky edges of the reference artwork.
constexpr size_t sprite_size = 9;

const array<string, sprite_size> cross_sprite = {{
    "##.....##",
    "###...###",
    ".###.###.",
    "..#####..",
    "...###...",
    "..#####..",
    ".###.###.",
    "###...###",
    "##.....##"
}};

const array<string, sprite_size> circle_sprite = {{
    "..#####..",
    ".#######.",
    "###...###",
    "##.....##",
    "##.....##",
    "##.....##",
    "###...###",
    ".#######.",
    "..#####.."
}};

} // namespace

class Game {
    public:
        // On game instantiation create window
        Game() : window(sf::VideoMode(sf::Vector2u(window_size)), window_caption, sf::Style::Titlebar | sf::Style::Close) {
            // Font is embedded in the binary, so nothing is read from disk
            if (!font.openFromMemory(assets::josefin_sans_regular_ttf,
                                     assets::josefin_sans_regular_ttf_size)) {
                cerr << "Failed to load the embedded font" << endl;
            }
        };

        /**
         * @brief Run game with all sfml components.
         */
        void run() {
            // Start game loop
            while (window.isOpen()){
                // Poll returns an empty optional once the queue is drained
                while (const optional event = window.pollEvent()) {
                    handle_event(*event); // Handle all events
                }

                display(); // Display on screen
            }
        }

        /**
         * @brief Top-left corner of a cell, in window pixels.
         */
        sf::Vector2f cell_origin(size_t x, size_t y) {
            return sf::Vector2f(
                board_border + x * (cell_size + grid_thickness),
                board_border + y * (cell_size + grid_thickness)
            );
        }

        /**
         * @brief Middle of a cell, where its mark is centred.
         */
        sf::Vector2f cell_center(size_t x, size_t y) {
            sf::Vector2f origin = cell_origin(x, y);
            return sf::Vector2f(origin.x + cell_size / 2.f, origin.y + cell_size / 2.f);
        }

        /**
         * @brief Draw the nine cells over the grid colour.
         *
         * The window is cleared to the grid colour beforehand, so the gaps left
         * between the cells form the separators and the outer frame at once.
         */
        void draw_cells(sf::Vector2i highlighted) {
            sf::RectangleShape cell(sf::Vector2f(cell_size, cell_size));

            for (size_t y = 0; y < 3; y++) {
                for (size_t x = 0; x < 3; x++) {
                    bool is_highlighted = (highlighted.x == (int) x && highlighted.y == (int) y);

                    cell.setFillColor(is_highlighted ? highlight_color : cell_color);
                    cell.setPosition(cell_origin(x, y));

                    window.draw(cell);
                }
            }
        }

        /**
         * @brief Draw a pixel-art sprite centred on a point.
         * @param center Where the middle of the sprite lands.
         * @param sprite Rows of '#' and '.' describing the filled squares.
         * @param color Fill colour of every square.
         */
        void draw_sprite(sf::Vector2f center, const array<string, sprite_size>& sprite, sf::Color color) {
            float span = sprite_size * sprite_unit;
            float origin_x = std::round(center.x - span / 2.f);
            float origin_y = std::round(center.y - span / 2.f);

            sf::RectangleShape pixel(sf::Vector2f(sprite_unit, sprite_unit));
            pixel.setFillColor(color);

            for (size_t row = 0; row < sprite_size; row++) {
                for (size_t column = 0; column < sprite[row].size(); column++) {
                    if (sprite[row][column] != '#') continue;

                    pixel.setPosition({
                        origin_x + column * sprite_unit,
                        origin_y + row * sprite_unit
                    });

                    window.draw(pixel);
                }
            }
        }

        void draw_game_over() {
            string game_over;

            if (board.get_winner() == player_type) {
                game_over = "Congratulations, you won!";
            }
            else if (board.get_winner() == ai_type) {
                game_over = "Unfortunately, you lost.";
            }
            else {
                game_over = "It is a tie";
            }

            // Font is mandatory at construction time
            sf::Text text(font, game_over, 60);
            text.setFillColor(text_color);

            // Get bounds of text box
            sf::FloatRect bounds = text.getLocalBounds();

            // Absolute padding, so a short message gets as much air as a long one
            Vector2f panel_size = sf::Vector2f(bounds.size.x + 90.f, bounds.size.y + 70.f);

            sf::RectangleShape panel(panel_size);

            // Set origin at center
            panel.setOrigin({panel_size.x / 2.f, panel_size.y / 2.f});
            panel.setFillColor(panel_color);
            panel.setOutlineColor(grid_color);
            panel.setOutlineThickness(4.f);

            panel.setPosition({window_size.x / 2.f, window_size.y / 2.f});

            // Local bounds carry their own offset, include it to center properly
            text.setOrigin(bounds.position + bounds.size / 2.f);
            // Set by origin point
            text.setPosition({window_size.x / 2.f, window_size.y / 2.f});

            window.draw(panel); // Show panel on window
            window.draw(text);
        }

        sf::Vector2i get_virtual_position(sf::Vector2i mouse_position) {
            // Mouse position outside of window return (-1, -1)
            if (mouse_position.x < 0 || mouse_position.x >= window_size.x
                || mouse_position.y < 0 || mouse_position.y >= window_size.y) {
                    return sf::Vector2i(-1, -1);
                }

            // The frame and the separators belong to the cell they follow, so
            // the board has no dead zones between cells
            auto to_index = [this](int pixel) {
                int index = (int) ((pixel - board_border) / (cell_size + grid_thickness));

                if (index < 0) return 0;
                if (index > 2) return 2;
                return index;
            };

            return sf::Vector2i(to_index(mouse_position.x), to_index(mouse_position.y));
        }

        void display() {
            window.clear(grid_color); // Gaps between cells become the grid

            // Not valide pos, use last virtual position
            sf::Vector2i highlighted = virtual_position;
            if (highlighted.x == -1 and highlighted.y == -1) {
                highlighted = last_virtual_position;
            }
            if (is_game_over) highlighted = sf::Vector2i(-1, -1);

            draw_cells(highlighted);

            auto grid = board.get_grid();

            for (size_t y = 0; y < grid.size(); y++) {
                for (size_t x = 0; x < grid[0].size(); x++) {
                    // Draw crosses and circles
                    if (grid[y][x] == Board::PlayerType::X) {
                        draw_sprite(cell_center(x, y), cross_sprite, cross_color);
                    }
                    else if (grid[y][x] == Board::PlayerType::O) {
                        draw_sprite(cell_center(x, y), circle_sprite, circle_color);
                    }
                }
            }

            // When is game over, display game over sign
            if (is_game_over) draw_game_over();

            if (virtual_position.x != -1) last_virtual_position = virtual_position;
            window.display(); // Update frame
        }

        void handle_event(const sf::Event& event) {
            // While game not over
            if (!is_game_over) {
                sf::Vector2i mouse_position = sf::Mouse::getPosition(window);

                virtual_position = get_virtual_position(mouse_position);
            }

            if (event.is<sf::Event::Closed>())
                window.close();
            // Check that virtual position valide, while mouse pressed and game
            else if (event.is<sf::Event::MouseButtonPressed>() && virtual_position.x != -1 && virtual_position.y != -1 && !is_game_over && board.is_free_coordinates(virtual_position.x, virtual_position.y)) {
                board.do_turn(virtual_position.x, virtual_position.y, Board::PlayerType::X); // Player do turn

                // Is was found a winner
                if (board.get_winner() != Board::PlayerType::None || board.is_full()) {
                    is_game_over = true;
                    return; // Avoid ai turn
                }

                ai.do_turn();

                // Is was found a winner
                if (board.get_winner() != Board::PlayerType::None || board.is_full()) {
                    is_game_over = true;
                    return; // Avoid ai turn
                }

            }
        }
    private:
        sf::Vector2i window_size = {900, 900};
        string window_caption = "Tic-Tac-Toe";

        // Palette sampled from assets/preview/banner.png
        Color grid_color {78, 91, 159, 255};      // separators and outer frame
        Color cell_color {16, 23, 56, 255};       // cell interior
        Color highlight_color {27, 37, 86, 255};  // cell under the cursor
        Color cross_color {231, 230, 232, 255};
        Color circle_color {86, 175, 250, 255};
        Color panel_color {16, 23, 56, 235};
        Color text_color {231, 230, 232, 255};

        Vector2i last_virtual_position {-1, -1}; // Store last cursor position
        Vector2i virtual_position {-1, -1}; // Current cursor position

        bool is_game_over = false;

        float board_border = 24;   // frame around the whole board
        float grid_thickness = 24; // separator between two cells
        float cell_size = (window_size.x - 2 * board_border - 2 * grid_thickness) / 3.f;
        // Whole pixels keep the sprite edges crisp
        float sprite_unit = std::floor(cell_size * 0.62f / sprite_size);

        Font font;

        // Player types
        Board::PlayerType player_type = Board::PlayerType::X;
        Board::PlayerType ai_type = Board::PlayerType::O;

        Board board;
        AI ai {board, ai_type};

        sf::RenderWindow window;
};

int main() {
    Game game;
    game.run();

    return 0;
}
