#include <moveGen.h>
#include <iostream>
#include <extraUtil.h>

#pragma region Directions and Offsets
const std::set<Util::Coordinate> Model::MoveGenerator::bishopDirs = {
    { 2, -1, -1 }, 
    { 1, -2, 1 }, 
    { -1, -1, 2 }, 
    { -2, 1, 1 }, 
    { -1, 2, -1 }, 
    { 1, 1, -2 }};

const std::set<Util::Coordinate> Model::MoveGenerator::rookDirs = {
    { 1, 0, -1 }, 
    { 1, -1, 0 }, 
    { 0, -1, 1 }, 
    { -1, 0, 1 }, 
    { -1, 1, 0 }, 
    { 0, 1, -1 }};

const std::set<Util::Coordinate> Model::MoveGenerator::knightOffsets = {
    { 3, -1, -2 }, 
    { 3, -2, -1 }, 
    { 2, -3, 1 }, 
    { 1, -3, 2 }, 
    { -1, -2, 3 }, 
    { -2, -1, 3 }, 
    { -3, 1, 2 }, 
    { -3, 2, 1 }, 
    { -2, 3, -1 }, 
    { -1, 3, -2 }, 
    { 1, 2, -3 }, 
    { 2, 1, -3 }};

const std::set<Util::Coordinate> Model::MoveGenerator::kingOffsets = {
    { 1, 0, -1 }, 
    { 1, -1, 0 }, 
    { 0, -1, 1 }, 
    { -1, 0, 1 }, 
    { -1, 1, 0 }, 
    { 0, 1, -1 },
    { 2, -1, -1 }, 
    { 1, -2, 1 }, 
    { -1, -1, 2 }, 
    { -2, 1, 1 }, 
    { -1, 2, -1 }, 
    { 1, 1, -2 }};

const std::set<Util::Coordinate> Model::MoveGenerator::whitePawnAttackOffsets = {
    { 1, 0, -1 },
    { 0, -1, 1}};

const std::set<Util::Coordinate> Model::MoveGenerator::blackPawnAttackOffsets = {
    { 0, 1, -1 },
    { -1, 0, 1}};
#pragma endregion

#pragma region Getters and Helpers
bool Model::MoveGenerator::isGameOver() const
{
    return moves.empty();
}

bool Model::MoveGenerator::isMarked(const Util::Coordinate& coord) const
{
    return board.getEnPassantTarget() == Util::Coordinate::toIndex(coord);
}

bool Model::MoveGenerator::isMyColor(const Util::Coordinate& coord) const
{
    return board.colorOfIndex(Util::Coordinate::toIndex(coord)) == myColor;
}

bool Model::MoveGenerator::isEnemyColor(const Util::Coordinate& coord) const
{
    return board.colorOfIndex(Util::Coordinate::toIndex(coord)) == enemyColor;
}

bool Model::MoveGenerator::isPawnStartSquare(const Util::Coordinate& coord) const
{
    return board.isPawnStartSquare(Util::Coordinate::toIndex(coord), myColor);
}

bool Model::MoveGenerator::isMyKingInCheck() const
{
    return inCheck;
}

bool Model::MoveGenerator::isOccupied(const Util::Coordinate& coord) const
{
    return board.isOccupied(Util::Coordinate::toIndex(coord));
}

bool Model::MoveGenerator::isBlockSquare(const Util::Coordinate& coord) const
{
    return blockSquares.find(coord) != blockSquares.end();
}

bool Model::MoveGenerator::isPinnedSquare(int index) const
{
    return pinned[index];
}

bool Model::MoveGenerator::isGivenPiece(const Util::Coordinate& coord, Model::PieceType type) const
{
    return board.typeOfIndex(Util::Coordinate::toIndex(coord) == type);
}

bool Model::MoveGenerator::coordHasMyKing(const Util::Coordinate& coord) const
{
    return Util::Coordinate::toIndex(coord) == myKingIndex;
}

std::optional<Model::Color> Model::MoveGenerator::winnerColor() const
{
    if (board.isSpecialDraw())
    {
        return Model::Color::EMPTY;
    }
    if (moves.empty())
    {
        if (isMyKingInCheck())
            return enemyColor;
        return Model::Color::EMPTY;
    }
    return {};
}
#pragma endregion

void Model::MoveGenerator::init()
{
    moves.clear();
    moves.reserve(64);
    pinned   = std::vector<bool>(91, false);
    attacked = std::vector<bool>(91, false);
    pinnedMoveDir = std::vector<Util::Coordinate>(91);
    blockSquares.clear();

    inCheck = false;
    inDoubleCheck = false;

    pawnAttackOffset = board.isWhiteToMove() ?  &whitePawnAttackOffsets : &blackPawnAttackOffsets;
    myKingIndex = board.isWhiteToMove() ? board.getWhiteKingIndex() : board.getBlackKingIndex();
    myColor = board.getCurrentColor();
    enemyColor = board.getOpponentColor();
}

#pragma region Enemy Attacks
void Model::MoveGenerator::generateAttacked()
{
    init();
    for (int index : board.getPiecePositions())
    {
        if (board.colorOfIndex(index) != enemyColor)
        {
            continue;
        }

        switch (board.typeOfIndex(index))
        {
        case Model::PieceType::KING:   generateKingAttacks(index);   break;
        case Model::PieceType::PAWN:   generatePawnAttacks(index);   break;
        case Model::PieceType::KNIGHT: generateKnightAttacks(index); break;
        case Model::PieceType::BISHOP: generateBishopAttacks(index); break;
        case Model::PieceType::ROOK:   generateRookAttacks(index);   break;
        case Model::PieceType::QUEEN:  generateQueenAttacks(index);  break;
        default:
            break;
        }
    }

    // In this case only king could move, so no need to check for pins
    if (inDoubleCheck)
    {
        return;
    }

    // Check for pins
    Util::Coordinate myKingCoord = Util::Coordinate::toCoordinate(myKingIndex);
    for (Util::Coordinate dir : rookDirs)
    {
        std::optional<int> friendlyIndex;
        bool foundEnemy = false;
        Util::Coordinate offset = myKingCoord + dir;
        
        while (offset.isValid() && !foundEnemy)
        {
            int index = Util::Coordinate::toIndex(offset);
            if (!isOccupied(offset))
            {
                offset += dir;
                continue;
            }
            
            if (board.colorOfIndex(index) == myColor)
            {
                if (friendlyIndex.has_value())
                {
                    break;
                }
                friendlyIndex.emplace(index);
            }

            if (board.colorOfIndex(index) == enemyColor && friendlyIndex.has_value())
            {
                foundEnemy = true;
                if (board.typeOfIndex(index) == Model::PieceType::ROOK || board.typeOfIndex(index) == Model::PieceType::QUEEN)
                {
                    pinned[friendlyIndex.value()] = true;
                    pinnedMoveDir[friendlyIndex.value()] = dir;
                }
            }

            offset += dir;
        }
    }

    for (Util::Coordinate dir : bishopDirs)
    {
        std::optional<int> friendlyIndex;
        bool foundEnemy = false;
        Util::Coordinate offset = myKingCoord + dir;
        
        while (offset.isValid() && !foundEnemy)
        {
            int index = Util::Coordinate::toIndex(offset);
            if (!isOccupied(offset))
            {
                offset += dir;
                continue;
            }
            
            if (board.colorOfIndex(index) == myColor)
            {
                if (friendlyIndex.has_value())
                {
                    break;
                }
                friendlyIndex.emplace(index);
            }

            if (board.colorOfIndex(index) == enemyColor && friendlyIndex.has_value())
            {
                foundEnemy = true;
                if (board.typeOfIndex(index) == Model::PieceType::BISHOP || board.typeOfIndex(index) == Model::PieceType::QUEEN)
                {
                    pinned[friendlyIndex.value()] = true;
                    pinnedMoveDir[friendlyIndex.value()] = dir;
                }
            }

            offset += dir;
        }
    }
}

void Model::MoveGenerator::generateKingAttacks(int from)
{
    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate offset : kingOffsets)
    {
        if ((fromCoord + offset).isValid())
            attacked[Util::Coordinate::toIndex(fromCoord + offset)] = true;
    }
}

void Model::MoveGenerator::generatePawnAttacks(int from)
{
    const std::set<Util::Coordinate>& oppColorPawnAttack = board.colorOfIndex(from) == WHITE ? whitePawnAttackOffsets : blackPawnAttackOffsets;
    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate offset : oppColorPawnAttack)
    {
        if ((fromCoord + offset).isValid())
        {
            int target = Util::Coordinate::toIndex(fromCoord + offset);
            attacked[target] = true;
            if (coordHasMyKing(fromCoord + offset))
            {
                if (inCheck)
                {
                    inDoubleCheck = true;
                    blockSquares.clear();
                }
                else 
                {
                    blockSquares.insert(Util::Coordinate::toCoordinate(from));
                    inCheck = true;
                }
            }
        }
    }
}

void Model::MoveGenerator::generateKnightAttacks(int from)
{

    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate offset : knightOffsets)
    {
        if ((fromCoord + offset).isValid())
        {
            attacked[Util::Coordinate::toIndex(fromCoord + offset)] = true;

            if (coordHasMyKing(fromCoord + offset))
            {
                if (inCheck)
                {
                    inDoubleCheck = true;
                    blockSquares.clear();
                }
                else 
                {
                    blockSquares.insert(Util::Coordinate::toCoordinate(from));
                    inCheck = true;
                }
            }
        }
    }
}

void Model::MoveGenerator::generateBishopAttacks(int from)
{
    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate dir : bishopDirs)
    {
        std::set<Util::Coordinate> possibleBlocks;
        Util::Coordinate offset = fromCoord + dir;
        while (offset.isValid() && (!isOccupied(offset) || coordHasMyKing(offset))) {
            possibleBlocks.insert(offset - dir);
            attacked[Util::Coordinate::toIndex(offset)] = true;
            if (coordHasMyKing(offset))
            {
                if (inCheck) 
                {
                    inDoubleCheck = true;
                    blockSquares.clear();
                }
                else
                {
                    inCheck = true;
                    blockSquares = possibleBlocks;
                }
            }
            offset += dir;
        }
        if (offset.isValid() && isOccupied(offset))
        {
            attacked[Util::Coordinate::toIndex(offset)] = true;
        }
    }
}

void Model::MoveGenerator::generateRookAttacks(int from)
{
    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate dir : rookDirs)
    {
        std::set<Util::Coordinate> possibleBlocks;
        Util::Coordinate offset = fromCoord + dir;
        while (offset.isValid() && (!isOccupied(offset) || coordHasMyKing(offset)))
        {
            attacked[Util::Coordinate::toIndex(offset)] = true;
            possibleBlocks.insert(offset - dir);
            if (coordHasMyKing(offset))
            {
                if (inCheck)
                {
                    inDoubleCheck = true;
                    blockSquares.clear();
                } 
                else
                {
                    inCheck = true;
                    blockSquares = possibleBlocks;
                }
            }
            offset += dir;
        }
        if (offset.isValid() && isOccupied(offset))
        {
            attacked[Util::Coordinate::toIndex(offset)] = true;
        }
    }
}

void Model::MoveGenerator::generateQueenAttacks(int from)
{
    generateBishopAttacks(from);
    generateRookAttacks(from);
}
#pragma endregion

#pragma region My Moves
void Model::MoveGenerator::generateKingMoves(int from, bool captureOnly)
{
    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate offset : kingOffsets)
    {
        Util::Coordinate target = fromCoord + offset;
        if (!target.isValid())
            continue;

        int targetInd = Util::Coordinate::toIndex(target);
        if (!attacked[targetInd] && !isMyColor(target))
        {
            if (!captureOnly || isEnemyColor(target))
                moves.push_back({from, targetInd});
        }
    }
}

void Model::MoveGenerator::generate
Moves(int from, bool captureOnly)
{
    if (inCheck && pinned[from])
    {
        return;
    }

    Util::Coordinate moveDir = board.isWhiteToMove()
        ? Util::Coordinate( 1, -1, 0 )
        : Util::Coordinate( -1, 1, 0 );

    Util::Coordinate markOffset = board.isWhiteToMove() 
        ? Util::Coordinate( -1, 1, 0 )
        : Util::Coordinate( 1, -1, 0 );

    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    #pragma region Pawn Move
    Util::Coordinate singleTarget = fromCoord + moveDir;
    if (singleTarget.isValid()
    && !isOccupied(singleTarget)
    &&  (!inCheck || isBlockSquare(singleTarget)) 
    && !captureOnly
    &&  (!pinned[from] || (moveDir == pinnedMoveDir[from] || -moveDir == pinnedMoveDir[from])))
    {
        int targetInd = Util::Coordinate::toIndex(singleTarget);
        if (board.isPromotionSquare(targetInd, myColor))
        {
            moves.push_back({from, targetInd, Move::PROMOTE_TO_KNIGHT});
            moves.push_back({from, targetInd, Move::PROMOTE_TO_BISHOP});
            moves.push_back({from, targetInd, Move::PROMOTE_TO_ROOK});
            moves.push_back({from, targetInd, Move::PROMOTE_TO_QUEEN});
        }
        else
        {
            moves.push_back({from, targetInd});
        }
    }

    Util::Coordinate doubleTarget = fromCoord + moveDir * 2;
    if ((isPawnStartSquare(fromCoord)) 
    && !isOccupied(singleTarget)
    && !isOccupied(doubleTarget)
    && (!inCheck || isBlockSquare(fromCoord + moveDir)) 
    && !captureOnly
    && (!pinned[from] || (moveDir == pinnedMoveDir[from] || -moveDir == pinnedMoveDir[from])))
    {
        moves.push_back({from, Util::Coordinate::toIndex(doubleTarget), Move::Flag::DOUBLE});
    }
    #pragma endregion

    #pragma region Pawn Attack
    for (Util::Coordinate offset : *pawnAttackOffset)
    {
        Util::Coordinate target = fromCoord + offset;
        Util::Coordinate epTarget = target + markOffset;

        if (pinned[from] && !(offset == pinnedMoveDir[from] || -offset == pinnedMoveDir[from]))
            continue;

        if (!target.isValid())
            continue;

        if (inCheck && !isBlockSquare(target))
            continue;

        if (!isEnemyColor(target) && !(epTarget.isValid() && isMarked(epTarget)))
            continue;

        int targetInd = Util::Coordinate::toIndex(target);
        if (isEnemyColor(target))
        {
            if (board.isPromotionSquare(targetInd, myColor))
            {
                moves.push_back({from, targetInd, Move::PROMOTE_TO_KNIGHT});
                moves.push_back({from, targetInd, Move::PROMOTE_TO_BISHOP});
                moves.push_back({from, targetInd, Move::PROMOTE_TO_ROOK});
                moves.push_back({from, targetInd, Move::PROMOTE_TO_QUEEN});
            }
            else
            {
                moves.push_back({from, targetInd});
            }
        }

        // This part checks whether the en passant move would 
        bool foundKing = false;
        bool foundRook = false;
        Util::Coordinate epDir = epTarget - fromCoord;
        Util::Coordinate epOffset = fromCoord + epDir;
        while ((epOffset.isValid() || -epOffset.isValid()) && !(foundKing && foundRook))
        {
            if (epOffset.isValid())
            {
                if (board.typeOfIndex(Util::Coordinate::toIndex(epOffset)) == Model::PieceType::KING && isMyColor(epOffset)) 
                    foundKing = true;
                if ((isGivenPiece(epOffset, Model::PieceType::ROOK) || isGivenPiece(epOffset, Model::PieceType::QUEEN)) && isEnemyColor(epOffset))
                    foundRook = true;
            }
            if (-epOffset.isValid())
            {
                if (board.typeOfIndex(Util::Coordinate::toIndex(-epOffset)) == Model::PieceType::KING && isMyColor(-epOffset)) 
                    foundKing = true;
                if ((isGivenPiece(-epOffset, Model::PieceType::ROOK) || isGivenPiece(-epOffset, Model::PieceType::QUEEN)) && isEnemyColor(-epOffset))
                    foundRook = true;
            }
            epOffset += epDir;
        }
        if (epTarget.isValid() && isMarked(epTarget) && isEnemyColor(epTarget)
        && !(foundKing && foundRook)
        )
        {
            moves.push_back({from, targetInd, Move::Flag::EN_PASSANT});
        }
    }
    #pragma endregion
}

void Model::MoveGenerator::generateKnightMoves(int from, bool captureOnly)
{
    if (pinned[from]) // Not a sliding piece, so can not move out of pin
    {
        return;
    }

    Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
    for (Util::Coordinate offset : knightOffsets)
    {
        Util::Coordinate target = fromCoord + offset;
        if (!target.isValid())
            continue;
        
        if (isMyColor(target))
            continue;

        if (inCheck && !isBlockSquare(target))
            continue;
        
        if (!captureOnly || isEnemyColor(target))
            moves.push_back({from, Util::Coordinate::toIndex(target)});
    }
}

void Model::MoveGenerator::generateBishopMoves(int from, bool captureOnly)
{
    if (inCheck && pinned[from])
    {
        return;
    }

    for (Util::Coordinate dir : bishopDirs)
    {
        if (pinned[from] && !(dir == pinnedMoveDir[from] || dir == -pinnedMoveDir[from]))
        {
            continue;
        }

        Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
        Util::Coordinate target = fromCoord + dir;
        while (target.isValid() && !isOccupied(target))
        {
            if (inCheck && !isBlockSquare(target))
            {
                target += dir;
                continue;
            }

            if (!captureOnly || isEnemyColor(target))
                moves.push_back({from, Util::Coordinate::toIndex(target)});
            target += dir;
        }
        if (target.isValid() && isEnemyColor(target)
        &&  (!inCheck || isBlockSquare(target)))
        {
            if (!captureOnly || isEnemyColor(target))
                moves.push_back({from, Util::Coordinate::toIndex(target)});
        }
    }
}

void Model::MoveGenerator::generateRookMoves(int from, bool captureOnly)
{
    if (inCheck && pinned[from])
    {
        return;
    }

    for (Util::Coordinate dir : rookDirs)
    {
        if (pinned[from] && !(dir == pinnedMoveDir[from] || dir == pinnedMoveDir[from]))
        {
            continue;
        }

        Util::Coordinate fromCoord = Util::Coordinate::toCoordinate(from);
        Util::Coordinate target = fromCoord + dir;
        while (target.isValid() && !isOccupied(target))
        {
            if (inCheck && !isBlockSquare(target))
            {
                target += dir;
                continue;
            }

            if (!captureOnly || isEnemyColor(target))
                moves.push_back({from, Util::Coordinate::toIndex(target)});
            target += dir;
        }
        if (target.isValid() && isEnemyColor(target)
        &&  (!inCheck || isBlockSquare(target)))
        {
            if (!captureOnly || isEnemyColor(target))
                moves.push_back({from, Util::Coordinate::toIndex(target)});
        }
    }
}

void Model::MoveGenerator::generateQueenMoves(int from, bool captureOnly)
{
    if (inCheck && pinned[from])
    {
        return;
    }

    generateBishopMoves(from, captureOnly);
    generateRookMoves(from, captureOnly);
}
#pragma endregion

const std::vector<Model::Move>& Model::MoveGenerator::getMoves() const
{
    return moves;
}

const std::vector<Model::Move>& Model::MoveGenerator::generateMoves(bool captureOnly)
{
    init();
    generateAttacked();
    generateKingMoves(myKingIndex, captureOnly);
    
    if (inDoubleCheck)
    {
        return moves;
    }

    for (int index : board.getPiecePositions())
    {
        if (board.colorOfIndex(index) != myColor)
        {
            continue;
        }

        switch (board.typeOfIndex(index))
        {
        case Model::PieceType::PAWN:   generatePawnMoves(index, captureOnly);   break;
        case Model::PieceType::KNIGHT: generateKnightMoves(index, captureOnly); break;
        case Model::PieceType::BISHOP: generateBishopMoves(index, captureOnly); break;
        case Model::PieceType::ROOK:   generateRookMoves(index, captureOnly);   break;
        case Model::PieceType::QUEEN:  generateQueenMoves(index, captureOnly);  break;
        default:
            break;
        }
    }

    // std::cout << pinned << "\n";
    // std::cout << pinnedMoveDir << "\n";
    // std::cout << attacked << "\n";
    // std::cout << blockSquares << "\n";

    return moves;
}

// Could be more optimised, but unnecessary for chessbot
std::vector<Model::Move> Model::MoveGenerator::getForIndex(int index) const
{
    std::vector<Model::Move> ret;
    std::copy_if(
        moves.begin(),
        moves.end(),
        std::back_inserter(ret),
        [index](const Model::Move& m) { return m.sourceIndex == index; }
    );
    return ret;
}
