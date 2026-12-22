#include <doctest/doctest.h>

#include <board.hpp>

#include "support.hpp"

using testing::board_from;

TEST_CASE("a fresh board is empty") {
    Board board;
    auto grid = board.get_grid();

    for (auto& row : grid) {
        for (auto cell : row) {
            CHECK(cell == Board::PlayerType::None);
        }
    }

    CHECK(board.get_winner() == Board::PlayerType::None);
    CHECK_FALSE(board.is_full());
    CHECK(board.get_free_coordinates().size() == 9);
}

TEST_CASE("do_turn takes (x, y) but stores at grid[y][x]") {
    // The axis order differs between the API and the storage; swapping them
    // transposes the board without any visible error.
    Board board;
    REQUIRE(board.do_turn(2, 0, Board::PlayerType::X));

    auto grid = board.get_grid();
    CHECK(grid[0][2] == Board::PlayerType::X);
    CHECK(grid[2][0] == Board::PlayerType::None);
}

TEST_CASE("do_turn rejects moves it cannot make") {
    Board board;
    REQUIRE(board.do_turn(1, 1, Board::PlayerType::X));

    SUBCASE("an occupied cell") {
        CHECK_FALSE(board.do_turn(1, 1, Board::PlayerType::O));
        CHECK(board.get_grid()[1][1] == Board::PlayerType::X);
    }

    SUBCASE("coordinates outside the board") {
        CHECK_FALSE(board.do_turn(3, 0, Board::PlayerType::O));
        CHECK_FALSE(board.do_turn(0, 3, Board::PlayerType::O));
    }

    SUBCASE("the None player") {
        CHECK_FALSE(board.do_turn(0, 0, Board::PlayerType::None));
        CHECK(board.get_grid()[0][0] == Board::PlayerType::None);
    }

    SUBCASE("a rejected move does not count as a turn") {
        // Eight more accepted moves must still be needed to fill the board
        for (std::size_t i = 0; i < 20; i++) {
            board.do_turn(3, 3, Board::PlayerType::O);
        }
        CHECK_FALSE(board.is_full());
    }
}

TEST_CASE("is_valid_coordinates and is_free_coordinates agree on the bounds") {
    Board board;

    CHECK(board.is_valid_coordinates(0, 0));
    CHECK(board.is_valid_coordinates(2, 2));
    CHECK_FALSE(board.is_valid_coordinates(3, 0));
    CHECK_FALSE(board.is_valid_coordinates(0, 3));

    CHECK(board.is_free_coordinates(2, 2));
    REQUIRE(board.do_turn(2, 2, Board::PlayerType::O));
    CHECK_FALSE(board.is_free_coordinates(2, 2));
    CHECK_FALSE(board.is_free_coordinates(3, 3));
}

TEST_CASE("get_winner detects each of the eight lines") {
    SUBCASE("top row") {
        auto board = board_from("XXX",
                                "OO.",
                                "...");
        CHECK(board.get_winner() == Board::PlayerType::X);
    }

    SUBCASE("middle row") {
        auto board = board_from("OO.",
                                "XXX",
                                "...");
        CHECK(board.get_winner() == Board::PlayerType::X);
    }

    SUBCASE("bottom row") {
        auto board = board_from("OO.",
                                "...",
                                "XXX");
        CHECK(board.get_winner() == Board::PlayerType::X);
    }

    SUBCASE("left column") {
        auto board = board_from("O..",
                                "O.X",
                                "O.X");
        CHECK(board.get_winner() == Board::PlayerType::O);
    }

    SUBCASE("middle column") {
        auto board = board_from(".O.",
                                "XOX",
                                ".O.");
        CHECK(board.get_winner() == Board::PlayerType::O);
    }

    SUBCASE("right column") {
        auto board = board_from("X.O",
                                "X.O",
                                "..O");
        CHECK(board.get_winner() == Board::PlayerType::O);
    }

    SUBCASE("main diagonal") {
        auto board = board_from("X.O",
                                ".XO",
                                "..X");
        CHECK(board.get_winner() == Board::PlayerType::X);
    }

    SUBCASE("anti-diagonal") {
        auto board = board_from("O.X",
                                "OX.",
                                "X..");
        CHECK(board.get_winner() == Board::PlayerType::X);
    }
}

TEST_CASE("get_winner stays None without a completed line") {
    SUBCASE("an empty board") {
        Board board;
        CHECK(board.get_winner() == Board::PlayerType::None);
    }

    SUBCASE("a line broken by the opponent") {
        auto board = board_from("XOX",
                                "...",
                                "...");
        CHECK(board.get_winner() == Board::PlayerType::None);
    }

    SUBCASE("a full board without a line") {
        auto board = board_from("XOX",
                                "XOO",
                                "OXX");
        REQUIRE(board.is_full());
        CHECK(board.get_winner() == Board::PlayerType::None);
    }
}

TEST_CASE("is_full becomes true on the ninth accepted move") {
    auto board = board_from("XOX",
                            "XOO",
                            "OX.");
    CHECK_FALSE(board.is_full());

    REQUIRE(board.do_turn(2, 2, Board::PlayerType::X));
    CHECK(board.is_full());
}

TEST_CASE("is_win_coordinate probes without keeping the mark") {
    auto board = board_from("XX.",
                            "OO.",
                            "...");

    SUBCASE("a cell that completes a line") {
        CHECK(board.is_win_coordinate(2, 0, Board::PlayerType::X));
        CHECK(board.is_win_coordinate(2, 1, Board::PlayerType::O));
    }

    SUBCASE("a cell that completes nothing") {
        CHECK_FALSE(board.is_win_coordinate(0, 2, Board::PlayerType::X));
    }

    SUBCASE("an occupied cell") {
        CHECK_FALSE(board.is_win_coordinate(0, 0, Board::PlayerType::X));
    }

    SUBCASE("the board is left untouched") {
        board.is_win_coordinate(2, 0, Board::PlayerType::X);

        CHECK(board.is_free_coordinates(2, 0));
        CHECK(board.get_winner() == Board::PlayerType::None);
        CHECK(board.get_free_coordinates().size() == 5);
    }
}

TEST_CASE("get_free_coordinates lists exactly the empty cells") {
    auto board = board_from("XO.",
                            ".X.",
                            "..O");

    auto free_cells = board.get_free_coordinates();
    REQUIRE(free_cells.size() == 5);

    for (auto cell : free_cells) {
        CHECK(board.is_free_coordinates(cell[0], cell[1]));
    }

    // Coordinates come back as {x, y}, matching what do_turn expects
    for (auto cell : free_cells) {
        CHECK(board.do_turn(cell[0], cell[1], Board::PlayerType::X));
    }
    CHECK(board.is_full());
}

TEST_CASE("reset returns the board to its initial state") {
    auto board = board_from("XOX",
                            "XOO",
                            "OXX");
    REQUIRE(board.is_full());

    board.reset();

    CHECK(board.get_winner() == Board::PlayerType::None);
    CHECK(board.get_free_coordinates().size() == 9);
    // The turn counter has to be cleared too, or is_full keeps reporting a
    // full board over an empty grid
    CHECK_FALSE(board.is_full());
}
