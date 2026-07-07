#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <board.h>
#include <random>
#include <string>

namespace Util
{
class Zobrist {
private:
    typedef unsigned long long ull;

    static constexpr char path[] = "../assets/zinit";
    static std::mt19937_64 random64Bit;

    static std::vector<ull> readRandomNumbers();
    static void writeRandomNumbers();
public:
    static constexpr int randomNumCount = 91 * 8 * 2 + 12 + 1;
    
    static ull pieces[91][8][2];
    static ull ep[12];
    static ull side;

    static std::string toString();
    static void init();
    
    static ull randomULL();
    static ull calculateZobristKey(const Model::Board& board);
};
}

#endif