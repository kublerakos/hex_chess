#include <tt.h>

void AI::TranspositionTable::clear()
{
    entries.clear(); // Fill with base
}

void AI::TranspositionTable::store(int value, Model::Move move, int depth, EvalType evaltype)
{
    entries[getIndex()] = { board.getZobristKey(),  value, move, depth, evaltype };
}

int AI::TranspositionTable::getEval(int depth, int alpha, int beta) const
{
    Entry entry = entries[getIndex()];

    if (entry.key == board.getZobristKey() && entry.depth >= depth)
    {
        if (entry.evalType == EXACT)
        {
            return entry.value;
        }

        if (entry.evalType == LOWERBOUND && entry.value <= alpha)
        {
            return entry.value;
        }

        if (entry.evalType == UPPERBOUND && entry.value >= beta)
        {
            return entry.value;
        }
    }
    return badEval;
}
