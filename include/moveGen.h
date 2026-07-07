#ifndef MOVEGEN_H
#define MOVEGEN_H

#include <board.h>
#include <coordinate.h>
#include <move.h>
#include <array>

namespace Model
{
class MoveGenerator
{
private:
    static const std::set<Util::Coordinate> bishopDirs;
    static const std::set<Util::Coordinate> rookDirs;
    static const std::set<Util::Coordinate> knightOffsets;
    static const std::set<Util::Coordinate> kingOffsets;
    static const std::set<Util::Coordinate> whitePawnAttackOffsets;
    static const std::set<Util::Coordinate> blackPawnAttackOffsets;

    const Model::Board& board;
    std::vector<Move> moves;
    std::vector<bool> pinned;
    std::vector<bool> attacked;
    std::vector<Util::Coordinate> pinnedMoveDir;
    std::set<Util::Coordinate> blockSquares;
    const std::set<Util::Coordinate>* pawnAttackOffset;

    bool inCheck;
    bool inDoubleCheck;

    int myKingIndex;
    Model::Color myColor;
    Model::Color enemyColor;

    void init();
    void generateKingAttacks(int from);
    void generatePawnAttacks(int from);
    void generateKnightAttacks(int from);
    void generateBishopAttacks(int from);
    void generateRookAttacks(int from);
    void generateQueenAttacks(int from);

    void generateKingMoves(int from, bool captureOnly);
    void generatePawnMoves(int from, bool captureOnly);
    void generateKnightMoves(int from, bool captureOnly);
    void generateBishopMoves(int from, bool captureOnly);
    void generateRookMoves(int from, bool captureOnly);
    void generateQueenMoves(int from, bool captureOnly);
public:
    explicit MoveGenerator(const Board& b)
        : board(b)
    {}
    
    bool isGameOver() const;
    bool isMyKingInCheck() const;
    bool isOccupied(const Util::Coordinate& coord) const;
    bool isMyColor(const Util::Coordinate& coord) const;
    bool isMarked(const Util::Coordinate& coord) const;
    bool isEnemyColor(const Util::Coordinate& coord) const;
    bool isPawnStartSquare(const Util::Coordinate& coord) const;
    bool isBlockSquare(const Util::Coordinate& coord) const;
    bool isPinnedSquare(int index) const;
    bool isGivenPiece(const Util::Coordinate& coord, Model::PieceType type) const;
    bool coordHasMyKing(const Util::Coordinate& coord) const;
    std::optional<Model::Color> winnerColor() const;

    const std::vector<Move>& getMoves() const;
    const std::vector<Move>& generateMoves(bool captureOnly);
    std::vector<Move> getForIndex(int index) const;
    void generateAttacked();
};
}

#endif