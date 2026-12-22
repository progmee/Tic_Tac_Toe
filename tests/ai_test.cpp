#include <doctest/doctest.h>

#include <ai.hpp>
#include <board.hpp>

#include "support.hpp"

using testing::board_from;
using testing::changed_cell;
using testing::count_marks;

namespace {

// The AI picks at random among equally good cells and cannot be seeded from
// outside, so every expectation is checked over repeated runs.
constexpr int REPEATS = 50;

} // namespace

TEST_CASE("the AI completes its own line when one is available") {
    for (int run = 0; run < REPEATS; run++) {
        auto before = board_from("OO.",
                                 "X..",
                                 ".X.");
        auto board = before;
        AI ai(board, Board::PlayerType::O);

        REQUIRE(ai.do_turn());

        auto played = changed_cell(before, board);
        CHECK(played[0] == 2);
        CHECK(played[1] == 0);
        CHECK(board.get_winner() == Board::PlayerType::O);
    }
}

TEST_CASE("the AI blocks the opponent's line when it has none of its own") {
    for (int run = 0; run < REPEATS; run++) {
        auto before = board_from("XX.",
                                 "O..",
                                 "...");
        auto board = before;
        AI ai(board, Board::PlayerType::O);

        REQUIRE(ai.do_turn());

        auto played = changed_cell(before, board);
        CHECK(played[0] == 2);
        CHECK(played[1] == 0);
        CHECK(board.get_winner() == Board::PlayerType::None);
    }
}

TEST_CASE("winning takes precedence over blocking") {
    for (int run = 0; run < REPEATS; run++) {
        // O completes at (2, 0), X threatens at (2, 1)
        auto before = board_from("OO.",
                                 "XX.",
                                 "...");
        auto board = before;
        AI ai(board, Board::PlayerType::O);

        REQUIRE(ai.do_turn());

        auto played = changed_cell(before, board);
        CHECK(played[0] == 2);
        CHECK(played[1] == 0);
        CHECK(board.get_winner() == Board::PlayerType::O);
    }
}

TEST_CASE("with nothing at stake the AI still plays a legal free cell") {
    for (int run = 0; run < REPEATS; run++) {
        Board before;
        Board board;
        AI ai(board, Board::PlayerType::O);

        REQUIRE(ai.do_turn());

        auto played = changed_cell(before, board);
        REQUIRE(played[0] < 3);
        REQUIRE(played[1] < 3);

        CHECK(board.get_grid()[played[1]][played[0]] == Board::PlayerType::O);
        CHECK(count_marks(board, Board::PlayerType::O) == 1);
        CHECK(count_marks(board, Board::PlayerType::X) == 0);
    }
}

TEST_CASE("the AI plays X just as well as O") {
    for (int run = 0; run < REPEATS; run++) {
        auto before = board_from("XX.",
                                 "OO.",
                                 "...");
        auto board = before;
        AI ai(board, Board::PlayerType::X);

        REQUIRE(ai.do_turn());

        auto played = changed_cell(before, board);
        CHECK(played[0] == 2);
        CHECK(played[1] == 0);
        CHECK(board.get_winner() == Board::PlayerType::X);
    }
}

TEST_CASE("the AI refuses to move on a full board") {
    auto before = board_from("XOX",
                             "XOO",
                             "OXX");
    auto board = before;
    REQUIRE(board.is_full());

    AI ai(board, Board::PlayerType::O);

    CHECK_FALSE(ai.do_turn());

    auto played = changed_cell(before, board);
    CHECK(played[0] == 3); // nothing changed
}

TEST_CASE("the AI keeps playing after the game is already decided") {
    // Characterisation, not an endorsement: AI::do_turn never asks who won, so
    // stopping the game is entirely the frontend's responsibility.
    auto board = board_from("XXX",
                            "OO.",
                            "...");
    REQUIRE(board.get_winner() == Board::PlayerType::X);

    AI ai(board, Board::PlayerType::O);

    CHECK(ai.do_turn());
    CHECK(count_marks(board, Board::PlayerType::O) == 3);
}
