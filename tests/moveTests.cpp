#include <gtest/gtest.h>
#include <board.h>
#include <string>

TEST(movingTests, makeMoveTest)
{
    Model::Board board;
    board.newGame();

    board.makeMove({46, 45}); // moving center white pawn forward

    ASSERT_EQ(board[46], Model::EMPTY);
    ASSERT_EQ(board[45], Model::WHITE + Model::PAWN);
}

TEST(movingTests, unMakeMoveTest)
{
    Model::Board board;
    board.newGame();
    std::string prevState = board.toString();

    board.makeMove({46, 45}); // moving center white pawn forward
    board.unMakeMove();
    std::string afterUnmakeState = board.toString();
    
    ASSERT_EQ(prevState, afterUnmakeState);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}