#ifndef CHESSBOT_H
#define CHESSBOT_H

#include <board.h>
#include <moveGen.h>
#include <move.h>
#include <tt.h>
#include <vector>

namespace AI{
class Chessbot
{
private:
    static constexpr int pawnVal   = 100;
    static constexpr int knightVal = 300;
    static constexpr int bishopVal = 300;
    static constexpr int rookVal   = 500;
    static constexpr int queenVal  = 900;

    static constexpr int mate = 100000;

    static constexpr int maxDepth = 2;
    static constexpr int maxTime = 5;

    Model::Board& board;
    Model::MoveGenerator moveGen;
    Model::Move bestMoveInIter;
    Model::Move bestMove;
    Model::Color botColor;

    TranspositionTable tt;

    int bestEvalInIter;
    int bestEval;

    bool abortSearch;

    int getPieceValue(int index) const;

    // Move ordering to find best move faster and prune more in search
    std::vector<Model::Move> orderedMoves(const bool captureOnly);

    // Current position evaluation
    int evaluate();

    // General purpose search
    int search(int depth, int initDepth, int alpha, int beta);

    // Search until no captures available in the position
    int quiescenceSearch(int alpha, int beta);

public:
    explicit Chessbot(Model::Board& board_, Model::Color color = Model::EMPTY)
        : board(board_)
        , moveGen(board_)
        , botColor(color)
        , tt(board, 64800)
    {}

    inline void setColor(Model::Color color) { botColor = color; }
    Model::Move makeBestMove();
};
}

#endif // CHESSBOT_H