#include <gtest/gtest.h>
#include <board.h>
#include <moveGen.h>

TEST(check, kingDoubleCheck)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("6/p5P/rp4PR/n1pb2P1N/q2p2P2Q/b1b1pP1NBBB/k9/n1p3P2/1p3KPR/p5P/3r2 w - 95 4");
    Model::MoveGenerator moveGen{board};

    auto moves = moveGen.generateMoves(false);

    ASSERT_EQ(moves.size(), 5);
}

TEST(pin, pinnedMovesTest)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("2q3/p5P/rp4P1/n1p3P1N/3p4BQ/b3pP1R1B1/k4b4/n2r1P1KN/1p3BPR/p5P/1b4 w - 94 4");
    Model::MoveGenerator moveGen{board};

    moveGen.generateMoves(false);

    auto rookMoves = moveGen.getForIndex(47);
    auto pawnMoves = moveGen.getForIndex(66);
    auto bishopMoves = moveGen.getForIndex(75);

    ASSERT_EQ(rookMoves.size(), 5);
    ASSERT_EQ(pawnMoves.size(), 1);
    ASSERT_EQ(bishopMoves.size(), 2);
}

TEST(pin, pinnedEnPassantTest)
{
    Model::Board board;
    board.emptyBoard();
    board.loadFromString("6/p5P/rp4PR/n1pb2P1N/q2p2P2Q/b1b1pP1NBBB/k9/n1p3P2/1p3KPR/p5P/3r2 w - 95 4");
    Model::MoveGenerator moveGen{board};

    moveGen.generateMoves(false);

    auto moves = moveGen.getForIndex(45);

    ASSERT_EQ(moves.size(), 0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}