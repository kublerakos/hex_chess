#include <model.h>
#include <fstream> // Writing and reading save files
#include <filesystem> // Listing all the save files for the model and deleting save files
#include <sstream>

void Model::make_move(const Move &m)
{
	bool found = false;
	for (auto& move : generate_legal_moves(_turn_of, false))
	{
		if (m == move)
		{
			found = true;
		}
	}
	if (!found)
	{
		std::cout << "Rejected move: " << m << "\n";
		return;
	}
	
	int piece = board[m.sourceIndex];
	if (m.moveFlag & Move::promotion)
	{
		piece = m.moveFlag;
	}
	
	if (is_occupied(m.targetIndex))
	{
		takenPieceHistory.push_back(board[m.targetIndex]);
	}
	else
	{
		takenPieceHistory.push_back({}); // Empty optional
	}
	remove_piece(m.sourceIndex);
	add_piece(m.targetIndex, piece);

	index_changed_event.raise(m.targetIndex);
	index_changed_event.raise(m.sourceIndex);

	if (m.en_passant)
	{
		switch (_turn_of)
		{
		case white:
			remove_piece(m.targetIndex + 1);
			index_changed_event.raise(m.targetIndex + 1);
			break;
		case black:
			remove_piece(m.targetIndex - 1);
			index_changed_event.raise(m.targetIndex - 1);
			break;
		}
	}

	enPassantTargetHistory.push_back(_en_passant_mark);
	_en_passant_mark.reset();
	if (m.marked)
	{
		_en_passant_mark.emplace(m.targetIndex);
	}

	int prev_color = _turn_of;
	switch(_turn_of)
	{
	case white:
		_turn_of = black;
		break;
	case black:
		round_changed.raise(++_rounds);
		_turn_of = white;
		break;
	}
	turn_changed.raise(_turn_of);

	moveHistory.push_back(m);
	// https://youtu.be/U4ogK0MIzqk?t=495

	const auto& new_moves = generate_legal_moves(_turn_of, false);
	if (new_moves.empty())
	{
		game_ended.raise(prev_color);
		isGameOver = true;
	}
}

void Model::unmake_move()
{
	if (moveHistory.empty())
		return;

	std::optional<int> taken_piece = *(--takenPieceHistory.end());
	takenPieceHistory.pop_back();
	Move last_move = *(--moveHistory.end());
	moveHistory.pop_back();
	std::optional<int> prev_mark = *(--enPassantTargetHistory.end());
	enPassantTargetHistory.pop_back();

	_en_passant_mark = prev_mark;

	switch (_turn_of)
	{
	case white:
		_turn_of = black;
		round_changed.raise(--_rounds);
		break;
	case black:
		_turn_of = white;
		break;
	}
	turn_changed.raise(_turn_of);

	if (last_move.en_passant)
	{
		switch (_turn_of)
		{
		case white:
			add_piece(last_move.targetIndex + 1, black | pawn);
			index_changed_event.raise(last_move.targetIndex + 1);
			break;
		case black:
			add_piece(last_move.targetIndex - 1, white | pawn);
			index_changed_event.raise(last_move.targetIndex - 1);
			break;
		}
	}

	if (last_move.moveFlag & Move::promotion)
	{
		add_piece(last_move.sourceIndex, _turn_of | pawn);
	}
	else
	{
		add_piece(last_move.sourceIndex, board[last_move.targetIndex]);
	}
	if (taken_piece.has_value())
		add_piece(last_move.targetIndex, taken_piece.value());
	else
		remove_piece(last_move.targetIndex);
	
	index_changed_event.raise(last_move.targetIndex);
	index_changed_event.raise(last_move.sourceIndex);
}

void Model::new_game()
{
	_piece_pos.clear();
	board = std::vector<int>(91, 0);

	add_piece(12, white | pawn);
	add_piece(19, white | pawn);
	add_piece(27, white | pawn);
	add_piece(36, white | pawn);
	add_piece(46, white | pawn);
	add_piece(57, white | pawn);
	add_piece(67, white | pawn);
	add_piece(76, white | pawn);
	add_piece(84, white | pawn);
	add_piece(20, white | rook);
	add_piece(77, white | rook);
	add_piece(29, white | knight);
	add_piece(69, white | knight);
	add_piece(48, white | bishop);
	add_piece(49, white | bishop);
	add_piece(50, white | bishop);
	add_piece(39, white | queen);
	add_piece(60, white | king);

	add_piece(6,  black | pawn);
	add_piece(14, black | pawn);
	add_piece(23, black | pawn);
	add_piece(33, black | pawn);
	add_piece(44, black | pawn);
	add_piece(54, black | pawn);
	add_piece(63, black | pawn);
	add_piece(71, black | pawn);
	add_piece(78, black | pawn);
	add_piece(13, black | rook);
	add_piece(70, black | rook);
	add_piece(21, black | knight);
	add_piece(61, black | knight);
	add_piece(42, black | bishop);
	add_piece(41, black | bishop);
	add_piece(40, black | bishop);
	add_piece(30, black | queen);
	add_piece(51, black | king);

	_turn_of = white;
	_rounds = 1;

	moveHistory.clear();
	takenPieceHistory.clear();
	enPassantTargetHistory.clear();

	isGameOver = false;
	new_game_event.raise();
	turn_changed.raise(_turn_of);
	round_changed.raise(_rounds);
}

void Model::generate_save_file_names(const std::string& dir)
{
	namespace fs = std::filesystem;

	_save_files = std::vector<std::string>();

	auto cwd = dir == "." 
		? fs::directory_iterator() 
		: fs::directory_iterator(dir);

	for (const auto& entry : cwd)
	{
		if (entry.path().extension() == ".csf")
		{
			std::string name = entry.path().filename().string();
			name.erase(name.find('.')) // Remove file extension
				.erase(0, 0); // Remove starting \" (Second parameter is the characters AFTER the pos)
			_save_files.push_back(name);
		}
	}
}

void Model::save_game(const std::string& save_name, const std::string& dir) const
{
	std::ofstream out;
	out.open(dir + "/" + save_name);

	if (out.is_open())
	{
		for (int piece : board)
		{
			out << piece << " ";
		}
		out << _turn_of << " ";
		out << _rounds << " ";
		if (_en_passant_mark.has_value())
		{
			out << _en_passant_mark.value() << " ";
		}
	}
	else 
	{
		std::cerr << "Could not open file: " << (dir + "/" + save_name) << "\n";
		return;
	}
	out.close();
}

void Model::load_game(const std::string& load_name, const std::string& dir)
{
	std::ifstream in;
	in.open(dir + "/" + load_name);
	if (in.is_open())
	{
		board = std::vector<int>(91);
		int piece;
		for (int i = 0; i < 91; ++i)
		{
			in >> piece;
			add_piece(i, piece);
		}
		in >> _turn_of;
		in >> _rounds;
		int mark_index;
		if (in >> mark_index)
		{
			_en_passant_mark.emplace(mark_index);
		}
	}
	else 
	{
		std::cerr << "Could not open file: " << (dir + "/" + load_name) << "\n";
		return;
	}
	in.close();

	moveHistory.clear();
	takenPieceHistory.clear();
	enPassantTargetHistory.clear();

	int opp_color = _turn_of == white ? black : white;

	isGameOver = false;
	new_game_event.raise();
	turn_changed.raise(_turn_of);
	round_changed.raise(_rounds);
}

void Model::delete_save_game(const std::string& save_name, const std::string& dir)
{
	namespace fs = std::filesystem;
	for (auto& entry : fs::directory_iterator(dir))
	{
		std::string name = entry.path().filename().string();
		name.erase(name.find('.'))
			.erase(0, 0);
		if (name == save_name)
		{
			std::remove(entry.path().string().c_str());
		}
	}
}

std::string Model::save_game_string() const
{
    std::stringstream stream;

	for (int piece : board)
	{
		stream << piece << " ";
	}
	stream << _turn_of << " ";
	stream << _rounds << " ";
	if (_en_passant_mark.has_value())
	{
		stream << _en_passant_mark.value() << " ";
	}
	
	return stream.str();
}

void Model::load_game_string(const std::string& content)
{
	std::stringstream stream(content);

	board = std::vector<int>(91);
	int piece;
	for (int i = 0; i < 91; ++i)
	{
		stream >> piece;
		add_piece(i, piece);
	}
	stream >> _turn_of;
	stream >> _rounds;
	int mark_index;
	if (stream >> mark_index)
	{
		_en_passant_mark.emplace(mark_index);
	}

	moveHistory.clear();
	takenPieceHistory.clear();
	enPassantTargetHistory.clear();

	int opp_color = _turn_of == white ? black : white;

	isGameOver = false;
	new_game_event.raise();
	turn_changed.raise(_turn_of);
	round_changed.raise(_rounds);
}

std::string Model::move_to_string(const Move &m)
{
    char piece_code;

	switch (board[m.sourceIndex] & type)
	{
	case pawn:   piece_code = 'p'; break;
	case king:   piece_code = 'k'; break;
	case knight: piece_code = 'n'; break;
	case bishop: piece_code = 'b'; break;
	case rook:   piece_code = 'r'; break;
	case queen:  piece_code = 'q'; break;
	default:
		break;
	}

	if ((board[m.sourceIndex] & color) == white)
	{
		piece_code -= 'a' - 'A';
	}
	return std::string(1, piece_code) + ": " + to_fen_coord(m.sourceIndex) + " -> " + to_fen_coord(m.targetIndex);
}

std::string Model::made_move_to_string(const Move &m)
{
	char piece_code;

	if (!m.moveFlag & Move::promotion)
		switch (board[m.targetIndex] & type)
		{
		case pawn:   piece_code = 'p'; break;
		case king:   piece_code = 'k'; break;
		case knight: piece_code = 'n'; break;
		case bishop: piece_code = 'b'; break;
		case rook:   piece_code = 'r'; break;
		case queen:  piece_code = 'q'; break;
		default:
			break;
		}
	else
		piece_code = 'p';

	if ((board[m.targetIndex] & color) == white)
	{
		piece_code -= 'a' - 'A';
	}
	return std::string(1, piece_code) + ": " + to_fen_coord(m.sourceIndex) + " -> " + to_fen_coord(m.targetIndex);
}

std::string Model::to_fen_coord(const int ind)
{
	char c = 'l';
	int n = 91 - ind;
    while (c-'a' >= 0 && n > file_lengths[c-'a'])
	{
		n -= file_lengths[c-'a'];
		--c;
	}
	if (c >= 'j')
		++c;
	return std::string(1, c) + std::to_string(n);
}

void Model::init_maps()
{
	double_insert(0, {0, 5});
	double_insert(1, {0, 7});
	double_insert(2, {0, 9});
	double_insert(3, {0, 11});
	double_insert(4, {0, 13});
	double_insert(5, {0, 15});
	double_insert(6, {1, 4});
	double_insert(7, {1, 6});
	double_insert(8, {1, 8});
	double_insert(9, {1, 10});
	double_insert(10, {1, 12});
	double_insert(11, {1, 14});
	double_insert(12, {1, 16});
	double_insert(13, {2, 3});
	double_insert(14, {2, 5});
	double_insert(15, {2, 7});
	double_insert(16, {2, 9});
	double_insert(17, {2, 11});
	double_insert(18, {2, 13});
	double_insert(19, {2, 15});
	double_insert(20, {2, 17});
	double_insert(21, {3, 2});
	double_insert(22, {3, 4});
	double_insert(23, {3, 6});
	double_insert(24, {3, 8});
	double_insert(25, {3, 10});
	double_insert(26, {3, 12});
	double_insert(27, {3, 14});
	double_insert(28, {3, 16});
	double_insert(29, {3, 18});
	double_insert(30, {4, 1});
	double_insert(31, {4, 3});
	double_insert(32, {4, 5});
	double_insert(33, {4, 7});
	double_insert(34, {4, 9});
	double_insert(35, {4, 11});
	double_insert(36, {4, 13});
	double_insert(37, {4, 15});
	double_insert(38, {4, 17});
	double_insert(39, {4, 19});
	double_insert(40, {5, 0});
	double_insert(41, {5, 2});
	double_insert(42, {5, 4});
	double_insert(43, {5, 6});
	double_insert(44, {5, 8});
	double_insert(45, {5, 10});
	double_insert(46, {5, 12});
	double_insert(47, {5, 14});
	double_insert(48, {5, 16});
	double_insert(49, {5, 18});
	double_insert(50, {5, 20});
	double_insert(51, {6, 1});
	double_insert(52, {6, 3});
	double_insert(53, {6, 5});
	double_insert(54, {6, 7});
	double_insert(55, {6, 9});
	double_insert(56, {6, 11});
	double_insert(57, {6, 13});
	double_insert(58, {6, 15});
	double_insert(59, {6, 17});
	double_insert(60, {6, 19});
	double_insert(61, {7, 2});
	double_insert(62, {7, 4});
	double_insert(63, {7, 6});
	double_insert(64, {7, 8});
	double_insert(65, {7, 10});
	double_insert(66, {7, 12});
	double_insert(67, {7, 14});
	double_insert(68, {7, 16});
	double_insert(69, {7, 18});
	double_insert(70, {8, 3});
	double_insert(71, {8, 5});
	double_insert(72, {8, 7});
	double_insert(73, {8, 9});
	double_insert(74, {8, 11});
	double_insert(75, {8, 13});
	double_insert(76, {8, 15});
	double_insert(77, {8, 17});
	double_insert(78, {9, 4});
	double_insert(79, {9, 6});
	double_insert(80, {9, 8});
	double_insert(81, {9, 10});
	double_insert(82, {9, 12});
	double_insert(83, {9, 14});
	double_insert(84, {9, 16});
	double_insert(85, {10, 5});
	double_insert(86, {10, 7});
	double_insert(87, {10, 9});
	double_insert(88, {10, 11});
	double_insert(89, {10, 13});
	double_insert(90, {10, 15});
}

int Model::king_checker_count(int king_index)
{
	int opp_color = (board[king_index] & color) == white ? black : white;

	const auto& copy = generate_pseudo_legal_moves(opp_color, false);
	int count = 0;
    for (auto& move : copy)
	{
		if (move.targetIndex == king_index)
		{
			++count;
			if (count > 1)
			{
				break;
			}
		}
	}
	return count;
}

std::vector<Move> Model::generate_pseudo_legal_moves(const int for_color, bool capture_only)
{
	std::vector<Move> ret;
	for (int index : _piece_pos)
	{
		if (for_color != (board[index] & color))
		{
			continue;
		}

		const auto& added_moves = generate_for_index(index, capture_only);
		std::copy(
			added_moves.begin(),
			added_moves.end(),
			std::back_inserter(ret)
		);
	}

	return ret;
}

std::vector<Move> Model::generate_for_index(const int index, const bool capture_only)
{
	std::vector<Move> ret;
    switch (board[index] & type)
	{
	case king:   ret = generate_king_moves(index, capture_only);   break;
	case knight: ret = generate_knight_moves(index, capture_only); break;
	case bishop: ret = generate_bishop_moves(index, capture_only); break;
	case rook:   ret = generate_rook_moves(index, capture_only);   break;
	case queen:  ret = generate_queen_moves(index, capture_only);  break;
	case pawn:   ret = generate_pawn_moves(index, capture_only);   break;
	default:
		break;
	}

	return ret;
}

std::vector<Move> Model::generate_king_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != king)
		return std::vector<Move>();

	std::vector<Move> ret;

	Coordinate origin = index_to_coord.at(from);

	const std::vector<Coordinate> variations = {
		{  0, -2 },
		{  0,  2 },
		{ -1, -1 },
		{  1, -1 },
		{ -1,  1 },
		{  1,  1 },
		{ -2,  0 },
		{  2,  0 },
		{ -1, -3 },
		{  1, -3 },
		{ -1,  3 },
		{  1,  3 }
	};

	for (auto& offset : variations)
	{
		Coordinate new_coord = origin + offset;
		
		if (in_bounds(new_coord)
		&& !same_color(from, coord_to_index.at(new_coord)))
		{
			insert_attack({from, coord_to_index.at(new_coord)});
			if (capture_only && is_occupied(coord_to_index.at(new_coord)))
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
			}
			else 
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
			}
		}
	}
}

std::vector<Move> Model::generate_pawn_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != pawn)
		return std::vector<Move>();

	std::vector<Move> ret;

	Coordinate origin = index_to_coord.at(from);

	std::vector<Coordinate> attacks = {
		{ -1,  1 },
		{  1,  1 }
	};

	int piece_color = (board[from] & color) == white ? white : black;

	int scalar;
	switch(piece_color)
	{
	case white: scalar = -1; break;
	case black: scalar =  1; break;
	}
	
	const std::set<int>& _pawn_starts = 
		(piece_color == white ? _white_pawn_starts : _black_pawn_starts);

	const std::set<int>& promotion_indexes = 
		(piece_color == white ? white_promotion : black_promotion);

	if (in_bounds(from + scalar)
	&& !is_occupied(from + scalar)
	&& !capture_only)
	{
		if (promotion_indexes.find(from + scalar) != promotion_indexes.end())
		{
			ret.push_back({from, from + scalar, piece_color | Move::upgr_knight});
			ret.push_back({from, from + scalar, piece_color | Move::upgr_bishop});
			ret.push_back({from, from + scalar, piece_color | Move::upgr_rook});
			ret.push_back({from, from + scalar, piece_color | Move::upgr_queen});
		}
		else
		{
			ret.push_back({from, from + scalar});
		}

		if (in_bounds(from + scalar * 2)
		&& !is_occupied(from + scalar * 2)
		&& _pawn_starts.find(from) != _pawn_starts.end())
		{
			ret.push_back({from, from + scalar * 2, Move::marked});
		}
	}

	for (auto& attack_offset : attacks)
	{
		Coordinate new_coord = origin + attack_offset * scalar;
		if (in_bounds(new_coord))
		{
			if (is_occupied(coord_to_index.at(new_coord))
			&& !same_color(from, coord_to_index.at(new_coord)))
			{
				if (promotion_indexes.find(from + scalar) != promotion_indexes.end())
				{
					ret.push_back({from, from + scalar, piece_color | Move::upgr_knight});
					ret.push_back({from, from + scalar, piece_color | Move::upgr_bishop});
					ret.push_back({from, from + scalar, piece_color | Move::upgr_rook});
					ret.push_back({from, from + scalar, piece_color | Move::upgr_queen});
				}
				else
				{
					ret.push_back({from, from + scalar});
				}
			}

			Coordinate en_passant = origin + attack_offset * scalar + Coordinate{0, -2 * scalar};
			if (in_bounds(en_passant)
			&& (board[coord_to_index.at(en_passant)] & type) == pawn
			&& !same_color(from, coord_to_index.at(en_passant))
			&& _en_passant_mark.has_value()
			&& _en_passant_mark.value() == coord_to_index.at(en_passant))
			{
				ret.push_back({from, coord_to_index.at(new_coord), Move::en_passant});
			}
		}
	}

	return ret;
}

std::vector<Move> Model::generate_knight_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != knight)
		return std::vector<Move>();
	
	std::vector<Move> ret;

	int col = index_to_coord.at(from)._col;
	int row = index_to_coord.at(from)._row;
	
	const std::vector<Coordinate> locations = {
		{ col + 2, row + 4 },
		{ col - 2, row + 4 },
		{ col + 2, row - 4 },
		{ col - 2, row - 4 },
		{ col + 1, row + 5 },
		{ col - 1, row + 5 },
		{ col + 1, row - 5 },
		{ col - 1, row - 5 },
		{ col + 3, row + 1 },
		{ col - 3, row + 1 },
		{ col + 3, row - 1 },
		{ col - 3, row - 1 }
	};

	for (auto& new_coord : locations)
	{
		if (in_bounds(new_coord)
		&& !same_color(from, coord_to_index.at(new_coord)))
		{
			if (capture_only && is_occupied(coord_to_index.at(new_coord)))
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
			}
			else 
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
			}
		}
	}

	return ret;
}

std::vector<Move> Model::generate_bishop_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != bishop)
		return std::vector<Move>();

	std::vector<Move> ret;

	Coordinate origin = index_to_coord.at(from);

	const std::vector<Coordinate> variations = {
		{ -2,  0 },
		{  2,  0 },
		{ -1, -3 },
		{  1, -3 },
		{ -1,  3 },
		{  1,  3 }
	};

	for (auto& offset : variations)
	{
		int scalar = 1;
		Coordinate new_coord = origin + offset * scalar;
		bool was_king = false;
		while (in_bounds(new_coord) && !is_occupied(coord_to_index.at(new_coord)))
		{
			ret.push_back({from, coord_to_index.at(new_coord)});
			++scalar;
			new_coord = origin + offset * scalar;
		}
		if (in_bounds(new_coord))
		{
			if (!same_color(from, coord_to_index.at(new_coord)))
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
				if ((board[coord_to_index.at(new_coord)] & type) == king)
					was_king = true;
			}
		}
		if (was_king)
		{
			++scalar;
			new_coord = origin + offset * scalar;
			while (in_bounds(new_coord))
			{
				++scalar;
				new_coord = origin + offset * scalar;
			}
		}
	}

	return ret;
}

std::vector<Move> Model::generate_rook_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != rook)
		return std::vector<Move>();

	std::vector<Move> ret;

	Coordinate origin = index_to_coord.at(from);

	const std::vector<Coordinate> variations = {
		{  0, -2 },
		{  0,  2 },
		{ -1, -1 },	
		{  1, -1 },
		{ -1,  1 },
		{  1,  1 }
	};

	for (auto& offset : variations)
	{
		int scalar = 1;
		Coordinate new_coord = origin + offset * scalar;
		bool was_king = false;
		while (in_bounds(new_coord) && !is_occupied(coord_to_index.at(new_coord)))
		{
			ret.push_back({from, coord_to_index.at(new_coord)});
			++scalar;
			new_coord = origin + offset * scalar;
		}
		if (in_bounds(new_coord))
		{
			if (!same_color(from, coord_to_index.at(new_coord)))
			{
				ret.push_back({from, coord_to_index.at(new_coord)});
				if ((board[coord_to_index.at(new_coord)] & type) == king)
					was_king = true;
			}
		}
		if (was_king)
		{
			++scalar;
			new_coord = origin + offset * scalar;
			while (in_bounds(new_coord))
			{
				// disallow moves behind the king
				++scalar;
				new_coord = origin + offset * scalar;
			}
		}
	}
}

std::vector<Move> Model::generate_queen_moves(const int from, const bool capture_only)
{
	if ((board[from] & type) != queen)
		return std::vector<Move>();

	const auto& bishop_moves = generate_bishop_moves(from, capture_only);
	const auto& rook_moves = generate_rook_moves(from, capture_only);

	std::copy(
		bishop_moves.begin(),
		bishop_moves.end(),
		std::back_inserter(rook_moves));

	return rook_moves;
}

std::vector<Move> Model::generate_legal_moves(const int for_color, const bool capture_only)
{
	std::vector<Move> pseudo = generate_pseudo_legal_moves(for_color, capture_only);
	std::vector<Move> ret;

	const std::vector<Coordinate> rook_variations = {
		{  0, -2 },
		{  0,  2 },
		{ -1, -1 },	
		{  1, -1 },
		{ -1,  1 },
		{  1,  1 }
	};

	const std::vector<Coordinate> bishop_variations = {
		{ -2,  0 },
		{  2,  0 },
		{ -1, -3 },
		{  1, -3 },
		{ -1,  3 },
		{  1,  3 }
	};

	int checked_king = for_color == white ? whiteKingIndex : blackKingIndex;
	Coordinate checked_king_coord = index_to_coord.at(checked_king);

	int opp_color = for_color == black ? white : black;

	std::set<Move> pinned_legals;
	std::set<int> block_indexes;
	std::set<int> pinned_pieces;
	std::set<int> attacking_pieces;
	for (auto& offset : bishop_variations)
	{
		int scalar = 1;
		int same_color_count = 0;
		bool opp_color_is_attacker = false;
		std::optional<int> pinned_ind;
		std::optional<int> opp_color_ind;
		std::set<int> possible_blocks;

		// This while is gathering data about the line, if there are checkers, pinned pieces, and records indexes as block positions
		while (in_bounds(checked_king_coord + offset * scalar) 
		&& !opp_color_ind.has_value() 
		&& same_color_count < 2)
		{
			int checked_ind = coord_to_index.at(checked_king_coord + offset * scalar);
			possible_blocks.insert(checked_ind);

			if ((board[checked_ind] & color) == for_color)
			{
				if (!pinned_ind.has_value())
				{
					pinned_ind.emplace(checked_ind);
				}
				++same_color_count;
			}

			if ((board[checked_ind] & color) == opp_color)
			{
				opp_color_ind.emplace(checked_ind);
				if ((board[checked_ind] & type) == bishop
				||  (board[checked_ind] & type) == queen)
				{
					opp_color_is_attacker = true;
					if (!pinned_ind.has_value())
					{
						attacking_pieces.insert(checked_ind);
					}
				}
			}
			++scalar;
		}

		// Add the pinned piece's invalid moves to an exception list
		if (opp_color_is_attacker && pinned_ind.has_value())
		{
			pinned_pieces.insert(pinned_ind.value());
			for (auto& move : pseudo)
			{
				if (move.sourceIndex == pinned_ind.value()
				&&  possible_blocks.find(move.targetIndex) != possible_blocks.end())
				{
					pinned_legals.insert(move);
				}
			}
		}

		// Record the block indexes
		if (opp_color_is_attacker && !pinned_ind.has_value())
		{
			for (auto& ind : possible_blocks)
			{
				block_indexes.insert(ind);
			}
		}
	}

	for (auto& offset : rook_variations)
	{
		int scalar = 1;
		int same_color_count = 0;
		bool opp_color_is_attacker = false;
		std::optional<int> pinned_ind;
		std::optional<int> opp_color_ind;
		std::set<int> possible_blocks;

		// This while is gathering data about the line, if there are checkers, pinned pieces, and records indexes as block positions
		while (in_bounds(checked_king_coord + offset * scalar) 
		&& !opp_color_ind.has_value() 
		&& same_color_count < 2)
		{
			int checked_ind = coord_to_index.at(checked_king_coord + offset * scalar);
			possible_blocks.insert(checked_ind);

			// Mark possible pinned pieces
			if ((board[checked_ind] & color) == for_color)
			{
				if (!pinned_ind.has_value())
				{
					pinned_ind.emplace(checked_ind);
				}
				++same_color_count;
			}

			// Find possible attacker
			if ((board[checked_ind] & color) == opp_color)
			{
				opp_color_ind.emplace(checked_ind);
				if ((board[checked_ind] & type) == rook
				||  (board[checked_ind] & type) == queen)
				{
					opp_color_is_attacker = true;
					// Add if not found a blocker
					if (!pinned_ind.has_value())
					{
						attacking_pieces.insert(checked_ind);
					}
				}
			}
			++scalar;
		}

		// Add the pinned piece's invalid moves to an exception list
		if (opp_color_is_attacker && pinned_ind.has_value())
		{
			pinned_pieces.insert(pinned_ind.value());
			for (auto& move : pseudo)
			{
				if (move.sourceIndex == pinned_ind.value()
				&&  possible_blocks.find(move.targetIndex) != possible_blocks.end())
				{
					pinned_legals.insert(move);
				}
			}
		}

		// Record the block indexes
		if (opp_color_is_attacker && !pinned_ind.has_value())
		{
			for (auto& ind : possible_blocks)
			{
				block_indexes.insert(ind);
			}
		}
	}

	std::set<int>& attacked = opp_color == white ? _white_attacked : _black_attacked;

	// Double check
	// only king moves
	if (attacking_pieces.size() > 1)
	{
		std::copy_if(
			pseudo.begin(),
			pseudo.end(),
			std::back_inserter(ret),
			[checked_king, attacking_pieces, attacked] (Move& m) 
			{
				return m.sourceIndex == checked_king && 
					(attacked.find(m.targetIndex) == attacked.end());
			}
		);
	}

	// Single check
	// Block / take attacker / king move
	if (attacking_pieces.size() == 1)
	{
		std::copy_if(
			pseudo.begin(),
			pseudo.end(),
			std::back_inserter(ret),
			[pinned_legals, attacking_pieces, attacked, checked_king, block_indexes, pinned_pieces](Move& m) 
			{
				if (m.sourceIndex == checked_king)
				{
					return attacked.find(m.targetIndex) == attacked.end();
				}
				if (pinned_pieces.find(m.sourceIndex) != pinned_pieces.end())
				{
					return pinned_legals.find(m) != pinned_legals.end();
				}
				return block_indexes.find(m.targetIndex) != block_indexes.end();
			}
		);
	}

	if (attacking_pieces.size() == 0)
	{
		std::copy_if(
			pseudo.begin(),
			pseudo.end(),
			std::back_inserter(ret),
			[checked_king, attacked, pinned_legals, pinned_pieces](Move& m) 
			{
				if (m.sourceIndex == checked_king)
				{
					return attacked.find(m.targetIndex) == attacked.end();
				}
				if (pinned_pieces.find(m.sourceIndex) != pinned_pieces.end())
				{
					return pinned_legals.find(m) != pinned_legals.end(); 
				}
				return true;
			}
		);
	}
}