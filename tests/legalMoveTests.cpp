#include <gtest/gtest.h>
#include <board.h>
#include <moveGen.h>

TEST(pawn, pawnMoveTest)
{
    Model::Board board;
    board.emptyBoard();
    // Load a table that has only one pawn in it
    board.loadFromString("6/7/8/9/10/5P5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);
    Model::Move expected_move = {45, 44};
    auto moves = moveGen.getForIndex(45);

    ASSERT_EQ(moves.size(), 1);
    ASSERT_EQ(moves[0], expected_move);
}

TEST(pawn, pawnPromotionTest)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("6/7/8/9/10/1P9/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(41);
    for (auto m : moves) { moveSet.insert(m); }

    ASSERT_EQ(moveSet.size(), 4); // 4 promotion options
    ASSERT_TRUE(moveSet.find({41, 40, Model::Move::PROMOTE_TO_BISHOP}) != moveSet.end());
    ASSERT_TRUE(moveSet.find({41, 40, Model::Move::PROMOTE_TO_KNIGHT}) != moveSet.end());
    ASSERT_TRUE(moveSet.find({41, 40, Model::Move::PROMOTE_TO_QUEEN}) != moveSet.end());
    ASSERT_TRUE(moveSet.find({41, 40, Model::Move::PROMOTE_TO_ROOK}) != moveSet.end());
}

TEST(pawn, pawnDoubleMoveTest)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("6/7/8/9/10/6P4/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);
    auto moves = moveGen.getForIndex(46);
    Model::Move step = {46, 45};
    Model::Move doubleStep = {46, 44, Model::Move::DOUBLE};

    ASSERT_EQ(moves.size(), 2);
    ASSERT_TRUE(moves[0] == step || moves[1] == step);
    ASSERT_TRUE(moves[0] == doubleStep || moves[1] == doubleStep);
}

TEST(pawn, pawnAttacksTest)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("6/7/8/9/4p5/5P5/4p5/9/8/7/6 w - 50 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(true);
    Model::Move leftAttack = {45, 34};
    Model::Move rightAttack = {45, 55};
    auto moves = moveGen.getForIndex(45);

    ASSERT_EQ(moves.size(), 2);
    ASSERT_TRUE(moves[0] == leftAttack || moves[1] == leftAttack);
    ASSERT_TRUE(moves[0] == rightAttack || moves[1] == rightAttack);
}

TEST(pawn, pawnEnPassantTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/5p4/5P5/5p4/9/8/7/6 w e5 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(true);

    auto moves = moveGen.getForIndex(45);
    Model::Move expectedMove = {45, 34, Model::Move::EN_PASSANT};

    ASSERT_EQ(moves.size(), 1);
    ASSERT_EQ(moves[0], expectedMove);
}

TEST(king, kingMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5K5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = { 
        33, 44, 54, 55, 65, 56, 57, 46, 36, 35, 25, 34 };

    ASSERT_EQ(moveSet.size(), 12);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

TEST(king, kingLimitedMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5K5/r9/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = { 
        33, 44, 65, 46, 36, 35, 25, 34 };

    ASSERT_EQ(moveSet.size(), 8);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

TEST(bishop, bishopMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5B5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = { 
        22, 33, 54, 62, 65, 81, 57, 68, 36, 28, 25, 9 };

    ASSERT_EQ(moveSet.size(), 12);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

TEST(rook, rookMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5R5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = { 
        40, 41, 42, 43, 44, 46, 47, 48, 49, 50,
        0, 7, 15, 24, 34, 56, 66, 75, 83, 90,
        5, 11, 18, 26, 35, 55, 64, 72, 79, 85 };

    ASSERT_EQ(moveSet.size(), 30);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

TEST(knight, knightMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5N5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = { 
        23, 32, 53, 63, 73, 74, 16, 17, 27, 37, 58, 67 };

    ASSERT_EQ(moveSet.size(), 12);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

TEST(queen, queenMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    // notice the 'e5' instead of '-' indicating the possibility of en passant
    board.loadFromString("6/7/8/9/10/5Q5/10/9/8/7/6 w - 100 1");
    Model::MoveGenerator moveGen{board};
    moveGen.generateMoves(false);

    std::set<Model::Move> moveSet;
    auto moves = moveGen.getForIndex(45);
    for (auto m : moves) { moveSet.insert(m); }

    std::set<int> expected_targets = {
        22, 33, 54, 62, 65, 81, 57, 68, 36, 28, 25, 9,
        40, 41, 42, 43, 44, 46, 47, 48, 49, 50,
        0, 7, 15, 24, 34, 56, 66, 75, 83, 90,
        5, 11, 18, 26, 35, 55, 64, 72, 79, 85 };

    ASSERT_EQ(moveSet.size(), 42);
    for (auto& move : moveSet)
    {
        ASSERT_TRUE(expected_targets.find(move.targetIndex) != expected_targets.end());
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}