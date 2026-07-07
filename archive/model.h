#ifndef MODEL_H
#define MODEL_H

#include <vector>
#include <map>
#include <set>
#include <event.h>
#include <algorithm>
#include <iterator>
#include <iostream>
#include <string>
#include <optional>

template<class T>
std::ostream& operator<<(std::ostream& os, std::vector<T> vec)
{
	if (vec.size() == 0)
	{
		return os << "[]";
	}

	os << "[0: " << *vec.begin();
	for (typename std::vector<T>::size_type i = 1; i != vec.size(); ++i)
	{
		os << ", " << i << ": " << vec[i];
	}
	return os << "]";
}

template<class T>
std::ostream& operator<<(std::ostream& os, std::set<T> set)
{
	if (set.size() == 0)
	{
		return os << "()";
	}

	os << "(" << *set.begin();
	for (auto i = ++set.begin(); i != set.end(); ++i)
	{
		os << ", " << *i;
	}
	return os << ")";
}

struct Move {
	static constexpr int none        = 0;
	static constexpr int en_passant  = 32;
	static constexpr int marked      = 33;
	static constexpr int upgr_knight = Model::knight;
	static constexpr int upgr_bishop = Model::bishop;
	static constexpr int upgr_rook   = Model::rook;
	static constexpr int upgr_queen  = Model::queen;
	static constexpr int promotion   = Model::type;

	int sourceIndex;
	int targetIndex;
	int moveFlag;

	Move()
		: sourceIndex(0)
		, targetIndex(0)
		, moveFlag(none)
	{}

	Move(int source, int target, int move_flags = none)
		: sourceIndex(source)
		, targetIndex(target)
		, moveFlag(move_flags)
	{}

	inline bool isInvalid()
	{
		return sourceIndex == 0 && targetIndex == 0;
	}

	friend std::ostream& operator<<(std::ostream& os, const Move& move)
    {
        return os << move.sourceIndex << " -> " << move.targetIndex << " (" << move.en_passant << move.marked << ")";
    }

	inline bool operator<(const Move& rhs) const
	{
		return (sourceIndex < rhs.sourceIndex ? true :
				(targetIndex < rhs.targetIndex ? true :
				moveFlag < rhs.moveFlag));
	}

	inline bool operator==(const Move& rhs) const
	{
		return sourceIndex == rhs.sourceIndex 
			&& targetIndex == rhs.targetIndex
			&& moveFlag == rhs.moveFlag;
	}

	inline bool operator!=(const Move& rhs) const
	{
		return !(*this == rhs);
	}
};

struct Coordinate
{
	int _col;
	int _row;

	Coordinate(int col, int row)
		: _col(col)
		, _row(row)
	{}

	friend std::ostream& operator<<(std::ostream& os, const Coordinate& coord)
    {
        return os << '(' << coord._col << ", " << coord._row << ')';
    }

	inline bool operator<(const Coordinate& rhs) const
	{
		return (_col == rhs._col ? _row < rhs._row : _col < rhs._col);
	}

	inline bool operator==(const Coordinate& rhs) const
	{
		return _col == rhs._col && _row == rhs._row;
	}

	inline bool operator!=(const Coordinate& rhs) const
	{
		return !(*this == rhs);
	}

	inline Coordinate operator*(int scalar) const
	{
		return {_col * scalar, _row * scalar};
	}

	inline Coordinate operator+(const Coordinate& rhs) const
	{
		return {_col + rhs._col, _row + rhs._row};
	}
};

class Model 
{
private:
	const std::set<int> _white_pawn_starts = {
		12, 19, 27, 36, 46, 57, 67, 76, 84
	};
	const std::set<int> _black_pawn_starts = {
		6, 14, 23, 33, 44, 54, 63, 71, 78
	};
	std::set<int> _piece_pos;
	std::optional<int> _en_passant_mark;
	std::vector<int> board;
	std::vector<Move> _test_moves;
	std::set<int> _white_attacked;
	std::set<int> _black_attacked;
	std::vector<std::string> _save_files;
	int _turn_of;
	int _rounds;
	
	void init_maps();

	inline void add_piece(const int index, const int piece)
	{
		board[index] = piece;
		if (piece != 0)
			_piece_pos.insert(index);
		if ((piece & type) == king)
		{
			switch (piece & color)
			{
			case white:
				whiteKingIndex = index;
				break;
			case black:
				blackKingIndex = index;
				break;
			}
		}
	}

	inline void remove_piece(const int index)
	{
		board[index] = 0;
		_piece_pos.erase(index);
	}

	inline void double_insert(const int index, const Coordinate& coord)
	{
		index_to_coord.insert({index, coord});
		coord_to_index.insert({coord, index});
	}

	inline bool same_color(const int index1, const int index2) const
	{
		return (board[index1] & color) == (board[index2] & color);
	}

	inline void insert_attack(Move m)
	{
		switch (board[m.sourceIndex] & color)
		{
		case white: _white_attacked.insert(m.targetIndex);
		case black: _black_attacked.insert(m.targetIndex);
		}
	}

	std::vector<Move> generate_pseudo_legal_moves(const int color, const bool capture_only);
	std::vector<Move> generate_for_index(const int index, const bool capture_only);
	std::vector<Move> generate_king_moves(const int index, const bool capture_only);
	std::vector<Move> generate_pawn_moves(const int index, const bool capture_only);
	std::vector<Move> generate_knight_moves(const int index, const bool capture_only);
	std::vector<Move> generate_bishop_moves(const int index, const bool capture_only);
	std::vector<Move> generate_rook_moves(const int index, const bool capture_only);
	std::vector<Move> generate_queen_moves(const int index, const bool capture_only);

public:
	static constexpr int file_lengths[] = { 6, 7, 8, 9, 10, 11, 10, 9, 8, 7, 6 };
	const std::set<int> white_promotion = { 0, 6, 13, 21, 30, 40, 51, 61, 70, 78, 85 };
	const std::set<int> black_promotion = { 5, 12, 20, 29, 39, 50, 60, 69, 77, 84, 90 };

	// Types
	static constexpr int none   = 0;
	static constexpr int king   = 1;
	static constexpr int pawn   = 2;
	static constexpr int knight = 3;
	static constexpr int bishop = 4;
	static constexpr int rook   = 5;
	static constexpr int queen  = 6;
	static constexpr int type   = king | pawn | knight | bishop | rook | queen;

	// Colors
	static constexpr int white  = 8;
	static constexpr int black  = 16;
	static constexpr int color  = white | black;

	int whiteKingIndex;
	int blackKingIndex;

	bool isGameOver;

	std::map<int, Coordinate> index_to_coord;
	std::map<Coordinate, int> coord_to_index;

	std::vector<Move> moveHistory;
	std::vector<std::optional<int>> takenPieceHistory;
	std::vector<std::optional<int>> enPassantTargetHistory;

	// Events
	event<int> index_changed_event;
	event<void> new_game_event;
	event<int> turn_changed;
	event<int> game_ended;
	event<int> round_changed;

	// Constructor
	Model()
		: board(91, 0)
		, _turn_of(white)
		, _rounds(1)
		, isGameOver()
	{
		init_maps();
		new_game();	
	}

	// Possibly inline public methods
	inline const std::vector<int>& table() const
		{ return board; }

	inline int operator[](const int index) const
		{ return board[index]; }

	inline bool in_bounds(const int index) const
		{ return 0 <= index && index < 91; }

	inline bool in_bounds(const Coordinate coord) const
		{ return coord_to_index.find(coord) != coord_to_index.end(); }

	inline const std::set<int>& piece_pos() const 
		{ return _piece_pos; }
	
	inline int turn_of() const 
		{ return _turn_of; }

	inline int rounds() const 
		{ return _rounds; }

	inline bool is_occupied(const int index) const
		{ return (board[index] & type) != 0; }

	inline const std::vector<std::string>& list_save_files() const
		{ return _save_files; }

	// Public methods
	void make_move(const Move& m);
	void unmake_move();
	void new_game();
	int king_checker_count(int king_index);
	void generate_save_file_names(const std::string& dir = "../saves");
	void save_game(const std::string& save_name, const std::string& dir = "../saves") const;
	void load_game(const std::string& load_name, const std::string& dir = "../saves");
	void delete_save_game(const std::string& save_name, const std::string& dir = "../saves");
	std::string save_game_string() const;
	void load_game_string(const std::string& content);
	std::vector<Move> generate_legal_moves(const int color, const bool capture_only);
	
	std::string move_to_string(const Move& m);
	std::string made_move_to_string(const Move& m);
	std::string to_fen_coord(const int ind);
};

#endif // MODEL_H