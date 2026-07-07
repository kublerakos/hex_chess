#include <chessbot.h>
#include <random>
#include <algorithm>
#include <deque>
#include <extraUtil.h>
#include <iostream>
#include <list>
#include <chrono>
#include <thread>
#include <coordinate.h>

// Not using limits.h because -INT_MIN == INT_MIN which is unwanted behaviour
#define POSINF 0x7fffffff
#define NEGINF (-POSINF)

namespace AI
{
int Chessbot::getPieceValue(int index) const
{
    switch (board.typeOfIndex(index))
    {
    case Model::PieceType::PAWN:   return pawnVal;   break;
    case Model::PieceType::KNIGHT: return knightVal; break;
    case Model::PieceType::BISHOP: return bishopVal; break;
    case Model::PieceType::ROOK:   return rookVal;   break;
    case Model::PieceType::QUEEN:  return queenVal;  break;
    default:
        return 0;
    }
}

std::vector<Model::Move> Chessbot::orderedMoves(bool captureOnly)
{
    struct pair {
        Model::Move move;
        int score;
    };

    moveGen.generateMoves(captureOnly);
    
    std::vector<pair> temp;
    temp.reserve(moveGen.getMoves().size());
    for (const Model::Move& m : moveGen.getMoves())
    {
        temp.push_back({ m, 0 });
    }

    for (std::vector<int>::size_type i = 0; i < temp.size(); ++i)
    {
        if (!tt.getMove().isInvalid() && tt.getMove() == temp[i].move)
        {
            temp[i].score = 10000;
            continue;
        }

        int movedPiece = board.typeOfIndex(temp[i].move.sourceIndex);
        int capturedPiece = board.typeOfIndex(temp[i].move.targetIndex);
        int flag = temp[i].move.moveFlag;

        if (capturedPiece == Model::NONE)
        {
            temp[i].score = getPieceValue(movedPiece) - getPieceValue(capturedPiece);
        }

        switch (flag)
        {
        case Model::Move::PROMOTE_TO_QUEEN:
            temp[i].score += queenVal;
            break;
        case Model::Move::PROMOTE_TO_ROOK:
            temp[i].score += rookVal;
            break;
        case Model::Move::PROMOTE_TO_BISHOP:
            temp[i].score += bishopVal;
            break;
        case Model::Move::PROMOTE_TO_KNIGHT:
            temp[i].score += knightVal;
            break;
        default:
            break;
        }

        /*
        { 0, 1, -1 },
        { -1, 0, 1}}
        */

        // Util::Coordinate source = Util::Coordinate::toCoordinate(temp[i].move.sourceIndex);
        // int pawn1 = Util::Coordinate::toIndex(source + {  });
        // int pawn2 = Util::Coordinate::toIndex(source + {  });

        // if ()
    }

    std::sort(
        temp.begin(),
        temp.end(),
        [](const pair& a, const pair& b) { return a.score > b.score; }
    );

    std::vector<Model::Move> ret;
    ret.reserve(moveGen.getMoves().size());

    std::transform(
        temp.begin(),
        temp.end(),
        std::back_inserter(ret),
        [](const pair& p) { return p.move; }
    );

    return ret;
}

int Chessbot:: evaluate()
{
    int result = 0;

    // Count material
    // Possibly add positional evaluation
    for (int ind : board.getPiecePositions())
    {
        int colorScalar = board.colorOfIndex(ind) == botColor ? -1 : 1;
        result += getPieceValue(ind) * colorScalar;
    }

    return result;
}

int Chessbot::search(int maxDepth, int plyFromStart, int alpha, int beta)
{
    typedef AI::TranspositionTable TT;

    if (abortSearch)
    {
        return evaluate();
    }

    if (maxDepth == 0)
    {
        int eval = -quiescenceSearch(-beta, -alpha);
        // int eval = quiescenceSearch(alpha, beta);
        // int eval = evaluate();
        return eval;
    }

    if (plyFromStart > 0)
    {
        alpha = std::max(alpha, -mate + plyFromStart);
        beta = std::min(beta, mate - plyFromStart);
        if (alpha >= beta)
        {
            return alpha;
        }
    }

    int storedValue = tt.getEval(maxDepth, alpha, beta);
    if (storedValue != tt.badEval)
    {
        if (plyFromStart == 0)
        {
            bestMoveInIter = tt.getMove();
            bestEvalInIter = tt.getEval();
        }
        return storedValue;
    }

    std::vector<Model::Move> possibleMoves = orderedMoves(false);
    if (possibleMoves.empty())
    {
        if (moveGen.isMyKingInCheck())
        {
            std::cout << board.getCurrentColor() << " Lost the game\n";
            return -(mate - plyFromStart); // Current player lost the game
        }
        std::cout << "Stalemate\n";
        return 0; // Stalemate
    }

    TT::EvalType evalType = TT::UPPERBOUND;
    Model::Move bestMoveInPos;

    for (auto& move : possibleMoves)
    {
        board.makeMoveEventless(move);
        int eval = -search(maxDepth - 1, plyFromStart + 1, -beta, -alpha);
        board.unMakeMoveEventless();
        
        if (eval >= beta)
        {
            tt.store(beta, move, maxDepth, TT::LOWERBOUND);
            return beta;
        }

        if (eval > alpha)
        {
            evalType = TT::EXACT;
            bestMoveInPos = move;

            alpha = eval;
            if (plyFromStart == 0)
            {
                bestMoveInIter = move;
                bestEvalInIter = eval;
            }
        }
    }

    tt.store(alpha, bestMoveInPos, maxDepth, evalType);

    return alpha;
}

int Chessbot::quiescenceSearch(int alpha, int beta)
{
    if (abortSearch)
    {
        return evaluate();
    }
    
    // One is not forced to make only capture moves
    int eval = evaluate();

    if (eval >= beta) 
    {
        return beta;
    }
    if (eval > alpha) 
    {
        alpha = eval;
    }


    std::vector<Model::Move> possibleMoves = orderedMoves(true);
    for (auto& move : possibleMoves)
    {
        board.makeMoveEventless(move);
        int eval = -quiescenceSearch(-beta, -alpha);
        board.unMakeMoveEventless();

        if (eval >= beta)
        {
            return beta;
        }
        if (eval > alpha)
        {
            alpha = eval;
        }
    }

    return alpha;
}

Model::Move Chessbot::makeBestMove()
{
    if (botColor == Model::EMPTY)
    {
        return Model::Move();
    }

    tt.clear();
    abortSearch = false;
    bestEvalInIter = NEGINF;
    bestMoveInIter = Model::Move();

    std::thread([this]() 
    { 
        std::this_thread::sleep_for(std::chrono::seconds(maxTime));
        abortSearch = true;
    }
    ).detach();

    for (int i = 0; i <= maxDepth; ++i)
    {
        search(i, 0, NEGINF, POSINF);
        std::cout << i << ": " << bestEval << "\n";
        if (abortSearch)
        {
            std::cout << "Search aborted! Highest depth reached: " << i << "\n";
            break;
        }
        else
        {
            bestEval = bestEvalInIter;
            bestMove = bestMoveInIter;
        }
    }

    if (!bestMove.isInvalid())
    {
        board.makeMove(bestMove);
        return bestMove;
    }
    else if (!moveGen.getMoves().empty())
    {
        board.makeMove(moveGen.getMoves()[0]);
        return moveGen.getMoves()[0];
    }

    return Model::Move();
}
}