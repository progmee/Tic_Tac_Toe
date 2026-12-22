#pragma once // Avoid double inclusion of files

#include <array>
#include <cstddef>
#include <string>

#include <board.hpp>

namespace testing {

/**
 * @brief Build a board from three rows of 'X', 'O' and '.' characters.
 *
 * Rows read top to bottom, characters left to right, so the literal looks like
 * the board does on screen. Marks are applied through do_turn, keeping the
 * internal turn counter consistent with the grid.
 */
inline Board board_from(const std::string& row0,
                        const std::string& row1,
                        const std::string& row2) {
    Board board;
    const std::string rows[3] = {row0, row1, row2};

    for (std::size_t y = 0; y < 3; y++) {
        for (std::size_t x = 0; x < 3; x++) {
            if (rows[y][x] == 'X') {
                board.do_turn(x, y, Board::PlayerType::X);
            }
            else if (rows[y][x] == 'O') {
                board.do_turn(x, y, Board::PlayerType::O);
            }
        }
    }

    return board;
}

/**
 * @brief Count the cells holding a given mark.
 */
inline std::size_t count_marks(Board& board, Board::PlayerType type) {
    std::size_t total = 0;
    auto grid = board.get_grid();

    for (auto& row : grid) {
        for (auto cell : row) {
            if (cell == type) total++;
        }
    }

    return total;
}

/**
 * @brief The single cell where two boards differ, as {x, y}.
 *
 * Returns {3, 3} when the boards are identical, which no valid coordinate can
 * collide with.
 */
inline std::array<std::size_t, 2> changed_cell(Board& before, Board& after) {
    auto grid_before = before.get_grid();
    auto grid_after = after.get_grid();

    for (std::size_t y = 0; y < 3; y++) {
        for (std::size_t x = 0; x < 3; x++) {
            if (grid_before[y][x] != grid_after[y][x]) {
                return {{x, y}};
            }
        }
    }

    return {{3, 3}};
}

} // namespace testing
