#ifndef TT_H
#define TT_H

#include <move.h>
#include <board.h>
#include <array>

namespace AI
{

typedef unsigned long long ull;

class TranspositionTable
{
public:
    enum EvalType {
        EXACT,
        LOWERBOUND,
        UPPERBOUND
    };

private:
    typedef TranspositionTable tt;

    struct Entry
    {
        ull key;
        int value;
        Model::Move move;
        int depth;
        EvalType evalType;

        Entry() 
            : key(-1)
            , value(0)
            , move({})
            , depth(0)
            , evalType(EXACT)
        {}

        Entry(ull key_, int value_, const Model::Move& move_, int depth_, EvalType evalType_)
            : key(key_)
            , value(value_)
            , move(move_)
            , depth(depth_)
            , evalType(evalType_)
        {}
    };

    const Model::Board& board;
    int tableSize;
    std::vector<Entry> entries;

    inline int getIndex() const { return board.getZobristKey() % tableSize; }

public:
    static constexpr int badEval = -99999;

    TranspositionTable(const Model::Board& board_, int size)
        : board(board_)
        , tableSize(size)
        , entries(size)
    {}

    inline const Model::Move& getMove() const { return entries[getIndex()].move; }
    inline int getEval() const { return entries[getIndex()].value; }

    void clear();
    void store(int value, Model::Move move, int depth, EvalType evalType);
    int getEval(int depth, int alpha, int beta) const;
};
}

#endif