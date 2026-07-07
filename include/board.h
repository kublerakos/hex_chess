#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <set>
#include <optional>
#include <event.h>
#include <move.h>
#include <string>

namespace Model
{
enum PieceType {
    NONE,
    KING,
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN
};

enum Color {
    EMPTY = 0,
    WHITE = -8,
    BLACK = 8
};

class Board
{
private:
    typedef unsigned long long ull;
    
	const std::set<int> whitePawnStarts = { 12, 19, 27, 36, 46, 57, 67, 76, 84 };
	const std::set<int> blackPawnStarts = { 6, 14, 23, 33, 44, 54, 63, 71, 78 };
    const std::set<int> whitePromotion  = { 0, 6, 13, 21, 30, 40, 51, 61, 70, 78, 85 };
    const std::set<int> blackPromotion  = { 5, 12, 20, 29, 39, 50, 60, 69, 77, 84, 90 };

    void addPiece(int index, int piece);
    void removePiece(int index);

    std::vector<int> board;
    std::set<int> piecePositions;
	std::optional<int> enPassantTarget;

    std::vector<ull> zobristHistory;
    std::vector<Move> moveHistory;
	std::vector<std::optional<int>> takenPiecesHistory;
	std::vector<std::optional<int>> enPassantTargetHistory;

    int whiteKingIndex;
	int blackKingIndex;

    bool whiteToMove;
    bool gameIsDrawn;
    int rounds;
    int movesUntilDraw;
    ull zobristKey;
public:
    event<void> newGameEvent;
    event<int> boardChangedAtEvent;
	event<bool> turnChangedEvent;
	event<int> roundChangedEvent;
    event<void> boardInfoChangedEvent;

    static constexpr int fileLengths[] = { 6, 7, 8, 9, 10, 11, 10, 9, 8, 7, 6 };

    inline PieceType typeOfIndex(int index) const
        { return (PieceType)(board[index] & (PAWN | KING | KNIGHT | BISHOP | ROOK | QUEEN)); }
    inline PieceType typeOfPiece(int piece) const
        { return (PieceType)(piece & (PAWN | KING | KNIGHT | BISHOP | ROOK | QUEEN)); }
    inline Color colorOfIndex(int index) const
        { return (Color)(board[index] & (WHITE | BLACK)); }
    inline Color colorOfPiece(int piece) const
        { return (Color)(piece & (WHITE | BLACK)); }

    Board() { newGame(); }

    inline const std::vector<int>& getBoard() const { return board; }
    inline const std::set<int>& getPiecePositions() const { return piecePositions; }
    inline const std::optional<int>& getEnPassantTarget() const { return enPassantTarget; }

    inline int getWhiteKingIndex() const { return whiteKingIndex; }
	inline int getBlackKingIndex() const { return blackKingIndex; }

    inline bool isPawnStartSquare(int index, Model::Color color) const
    {
        return color == WHITE
            ? whitePawnStarts.find(index) != whitePawnStarts.end()
            : blackPawnStarts.find(index) != blackPawnStarts.end();
    }

    inline bool isPromotionSquare(int index, Model::Color color) const 
    { 
        return color == WHITE 
            ? whitePromotion.find(index) != whitePromotion.end()
            : blackPromotion.find(index) != blackPromotion.end();
    }

    inline const std::vector<Move>& getMoveHistory() const { return moveHistory; }
    inline const std::vector<std::optional<int>>& getTakenPiecesHistory() const { return takenPiecesHistory; }
    inline const std::vector<std::optional<int>>& getEnPassantTargetHistory() const { return enPassantTargetHistory; }

    inline Color getCurrentColor() const { return whiteToMove ? WHITE : BLACK; }
    inline Color getOpponentColor() const { return whiteToMove ? BLACK : WHITE; }
    inline bool isWhiteToMove() const { return whiteToMove; }
    inline bool isSpecialDraw() const { return gameIsDrawn; }
    inline int getRounds() const { return rounds; }
    inline int getMovesUntilDraw() const { return movesUntilDraw; }

    inline int operator[](int index) const { return board[index]; }
    inline bool isOccupied(int index) const { return board[index] != NONE; }
    inline ull getZobristKey() const { return zobristKey; }
    int getFileIndex(int index) const;


    void makeMoveEventless(const Move& m);
    void makeMove(const Move& m);
    std::optional<Model::Move> unMakeMoveEventless();
	std::optional<Model::Move> unMakeMove();

    std::string moveToString(const Move& m) const;
	std::string madeMoveToString(const Move& m) const;
	std::string toBoardCoord(const int ind) const;
    std::string indexToString(const int ind) const;
    std::string pieceToString(int piece) const;

    std::string toString() const;
	void loadFromString(const std::string& content);

    std::vector<std::string> generateSaveFileNames(const std::string& dir = "../saves");

    void newGame();
    void emptyBoard();
    void saveGame(const std::string& saveName, const std::string& dir = "../saves") const;
	void loadGame(const std::string& loadName, const std::string& dir = "../saves");
    void deleteGame(const std::string& saveName, const std::string& dir = "../saves") const;
};
}

#endif