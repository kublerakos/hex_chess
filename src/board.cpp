#include <board.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <extraUtil.h>
#include <zobrist.h>

void Model::Board::addPiece(int index, int piece)
{
	if (!(0 <= index && index <= 90))
	{
		return;
	}

    board[index] = piece;
    if (piece != 0)
        piecePositions.insert(index);
    
    if (typeOfIndex(index) == KING) 
    {
        switch (colorOfIndex(index))
        {
        case WHITE: whiteKingIndex = index; break;
        case BLACK: blackKingIndex = index; break;
		default:
			break;
        }
    }
}

void Model::Board::removePiece(int index)
{
    board[index] = 0;
    piecePositions.erase(index);
}

int Model::Board::getFileIndex(int index) const
{
	if (index < 6)
		return 0;
	else if (index < 13)
		return 1;
	else if (index < 21)
		return 2;
	else if (index < 30)
		return 3;
	else if (index < 40)
		return 4;
	else if (index < 51)
		return 5;
	else if (index < 61)
		return 6;
	else if (index < 70)
		return 7;
	else if (index < 78)
		return 8;
	else if (index < 85)
		return 9;
	else if (index <= 90)
    	return 10;
	return -1;
}

void Model::Board::makeMoveEventless(const Move& m)
{
	int colorIndex = whiteToMove ? 0 : 1;
	int oppColorIndex = whiteToMove ? 1 : 0;

	bool pawnPushed = false;
	bool takenPiece = false;

	if (colorOfIndex(m.sourceIndex) == colorOfIndex(m.targetIndex))
	{
		std::cout << moveHistory << ", " << m << " Same color\n";
	}

	if (typeOfIndex(m.targetIndex) == KING)
	{
		std::cout << moveHistory << ", " << m << " Taking a king\n";
	}

	if (typeOfIndex(m.sourceIndex) == PAWN)
	{
		pawnPushed = true;
	}

	Model::PieceType piece = typeOfIndex(m.sourceIndex);
	if (m.isPromotion())
	{
		piece = (Model::PieceType)m.moveFlag;
	}
	
	if (isOccupied(m.targetIndex))
	{
		takenPiece = true;
		takenPiecesHistory.push_back(board[m.targetIndex]);
		zobristKey ^= Util::Zobrist::pieces[m.targetIndex][typeOfIndex(m.targetIndex)][oppColorIndex];
	}
	else
	{
		takenPiecesHistory.push_back({}); // Empty optional
	}

	zobristKey ^= Util::Zobrist::pieces[m.sourceIndex][typeOfIndex(m.sourceIndex)][colorIndex];
	zobristKey ^= Util::Zobrist::pieces[m.targetIndex][typeOfIndex(m.targetIndex)][colorIndex];

	removePiece(m.sourceIndex);
	addPiece(m.targetIndex, getCurrentColor() | piece);

	if (m.moveFlag == Move::EN_PASSANT)
	{
		switch (getCurrentColor())
		{
		case WHITE:
			removePiece(m.targetIndex + 1); 
			zobristKey ^= Util::Zobrist::pieces[m.targetIndex + 1][PAWN][oppColorIndex];
			break;
		case BLACK:
			zobristKey ^= Util::Zobrist::pieces[m.targetIndex - 1][PAWN][oppColorIndex];
			removePiece(m.targetIndex - 1);
			break;
		default:
			break;
		}
	}

	enPassantTargetHistory.push_back(enPassantTarget);
	if (enPassantTarget.has_value())
	{
		zobristKey ^= Util::Zobrist::ep[enPassantTarget.value()];
	}

	enPassantTarget.reset();
	if (m.moveFlag == Move::DOUBLE)
	{
		enPassantTarget.emplace(m.targetIndex);
		zobristKey ^= Util::Zobrist::ep[getFileIndex(enPassantTarget.value()) + 1];
	}

	zobristKey ^= Util::Zobrist::side;

	if (takenPiece || pawnPushed)
		movesUntilDraw = 100;
	else
		--movesUntilDraw;

	bool threefoldRepetition = std::count(
		zobristHistory.begin(),
		zobristHistory.end(),
		zobristKey
	) >= 3;

	if (movesUntilDraw == 0 || threefoldRepetition)
	{
		gameIsDrawn = true;
	}

	zobristHistory.push_back(zobristKey);

	whiteToMove = !whiteToMove;

	if (whiteToMove)
		++rounds;

	moveHistory.push_back(m);
}

void Model::Board::makeMove(const Move& m)
{
	makeMoveEventless(m);

	boardChangedAtEvent.raise(m.targetIndex);
	boardChangedAtEvent.raise(m.sourceIndex);

	if (m.moveFlag == Move::EN_PASSANT)
	{
		switch (getOpponentColor())
		{
		case WHITE: boardChangedAtEvent.raise(m.targetIndex + 1); break;
		case BLACK: boardChangedAtEvent.raise(m.targetIndex - 1); break;
		default:
			break;
		}
	}

	if (whiteToMove)
	{
		roundChangedEvent.raise(rounds);
	}

	turnChangedEvent.raise(whiteToMove);

	boardInfoChangedEvent.raise();
}

std::optional<Model::Move> Model::Board::unMakeMoveEventless()
{
    if (moveHistory.empty())
		return {};

	Move lastMove = *(--moveHistory.end());
	std::optional<int> takenPiece = *(--takenPiecesHistory.end());
	std::optional<int> prevEpTarget = *(--enPassantTargetHistory.end());

	zobristHistory.pop_back();
	moveHistory.pop_back();
	takenPiecesHistory.pop_back();
	enPassantTargetHistory.pop_back();

	if (whiteToMove)
		--rounds;

	whiteToMove = !whiteToMove;
	zobristKey ^= Util::Zobrist::side;

	enPassantTarget = prevEpTarget;
	if (enPassantTarget.has_value())
	{
		zobristKey ^= Util::Zobrist::ep[getFileIndex(enPassantTarget.value()) + 1];
	}

	int colorIndex = whiteToMove ? 0 : 1;
	int oppColorIndex = whiteToMove ? 1 : 0;

	if (lastMove.moveFlag == Move::EN_PASSANT)
	{
		switch (getCurrentColor())
		{
		case WHITE:
			zobristKey ^= Util::Zobrist::pieces[lastMove.targetIndex + 1][PAWN][oppColorIndex];
			addPiece(lastMove.targetIndex + 1, BLACK | PAWN);
			break;
		case BLACK: 

			zobristKey ^= Util::Zobrist::pieces[lastMove.targetIndex - 1][PAWN][oppColorIndex];
			addPiece(lastMove.targetIndex - 1, WHITE | PAWN); 
			break;
		default:
			break;
		}
	}

	if (takenPiece.has_value() && colorOfPiece(takenPiece.value()) == colorOfIndex(lastMove.targetIndex))
	{
		std::cout << moveHistory << ", " << lastMove << " Unmade same color taking\n";
	}

	// remove pawn promotion
	if (lastMove.isPromotion())
	{
		zobristKey ^= Util::Zobrist::pieces[lastMove.sourceIndex][PAWN][colorIndex];
		addPiece(lastMove.sourceIndex, getCurrentColor() | PAWN);
	}
	else
	{
		zobristKey ^= Util::Zobrist::pieces[lastMove.sourceIndex][typeOfIndex(lastMove.sourceIndex)][colorIndex];
		addPiece(lastMove.sourceIndex, board[lastMove.targetIndex]);
	}

	// place back the taken piece
	if (takenPiece.has_value())
	{
		zobristKey ^= Util::Zobrist::pieces[lastMove.targetIndex][typeOfIndex(lastMove.targetIndex)][colorIndex];
		zobristKey ^= Util::Zobrist::pieces[lastMove.targetIndex][typeOfIndex(lastMove.targetIndex)][oppColorIndex];
		addPiece(lastMove.targetIndex, takenPiece.value());
	}
	else
	{
		zobristKey ^= Util::Zobrist::pieces[lastMove.targetIndex][typeOfIndex(lastMove.targetIndex)][colorIndex];
		removePiece(lastMove.targetIndex);
	}

	if (colorOfIndex(lastMove.sourceIndex) == colorOfIndex(lastMove.targetIndex))
	{
		std::cout << moveHistory << ", " << lastMove << " Unmaking\n";
	}

	return lastMove;
}

std::optional<Model::Move> Model::Board::unMakeMove()
{
	std::optional<Move> moveHolder = unMakeMoveEventless();
    if (!moveHolder.has_value())
		return moveHolder;

	Move lastMove = moveHolder.value();

	if (getCurrentColor() == WHITE)
		roundChangedEvent.raise(rounds);
	
	turnChangedEvent.raise(whiteToMove);

	if (lastMove.moveFlag == Move::EN_PASSANT)
	{
		switch (getCurrentColor())
		{
		case WHITE: boardChangedAtEvent.raise(lastMove.targetIndex + 1); break;
		case BLACK: boardChangedAtEvent.raise(lastMove.targetIndex - 1); break;
		default:
			break;
		}
	}
	
	boardChangedAtEvent.raise(lastMove.targetIndex);
	boardChangedAtEvent.raise(lastMove.sourceIndex);

	boardInfoChangedEvent.raise();

	return moveHolder;
}

std::string Model::Board::moveToString(const Move& m) const
{
    char piece_code;

	switch (typeOfIndex(m.sourceIndex))
	{
	case PAWN:   piece_code = 'p'; break;
	case KING:   piece_code = 'k'; break;
	case KNIGHT: piece_code = 'n'; break;
	case BISHOP: piece_code = 'b'; break;
	case ROOK:   piece_code = 'r'; break;
	case QUEEN:  piece_code = 'q'; break;
	default:
		break;
	}

	if (colorOfIndex(m.sourceIndex) == WHITE)
	{
		piece_code -= 'a' - 'A';
	}
	return std::string(1, piece_code) + ": " + toBoardCoord(m.sourceIndex) + " -> " + toBoardCoord(m.targetIndex);
}

std::string Model::Board::madeMoveToString(const Move& m) const
{
    char piece_code;

	if (!m.isPromotion())
		switch (typeOfIndex(m.targetIndex))
		{
		case PAWN:   piece_code = 'p'; break;
		case KING:   piece_code = 'k'; break;
		case KNIGHT: piece_code = 'n'; break;
		case BISHOP: piece_code = 'b'; break;
		case ROOK:   piece_code = 'r'; break;
		case QUEEN:  piece_code = 'q'; break;
		default:
			break;
		}
	else
		piece_code = 'p';

	if (colorOfIndex(m.targetIndex) == WHITE)
	{
		piece_code -= 'a' - 'A';
	}
	return std::string(1, piece_code) + ": " + toBoardCoord(m.sourceIndex) + " -> " + toBoardCoord(m.targetIndex);
}

std::string Model::Board::toBoardCoord(const int ind) const
{
    char c = 'l';
	int n = 91 - ind;
    while (c-'a' >= 0 && n > fileLengths[c-'a'])
	{
		n -= fileLengths[c-'a'];
		--c;
	}
	if (c >= 'j')
		++c;
	return std::string(1, c) + std::to_string(n);
}

std::string Model::Board::indexToString(const int ind) const
{
    std::string ret;
	switch (colorOfIndex(ind))
	{
	case WHITE: ret += "White "; break;
	case BLACK: ret += "Black "; break;
	default:
		return "None";
	}

	switch (typeOfIndex(ind))
	{
	case KING: ret += "king"; break;
	case PAWN: ret += "pawn"; break;
	case KNIGHT: ret += "knight"; break;
	case BISHOP: ret += "bishop"; break;
	case ROOK: ret += "rook"; break;
	case QUEEN: ret += "queen"; break;
	default:
		return "None";
	}
	return ret;
}

std::string Model::Board::pieceToString(int piece) const
{
	std::string ret = "";

	switch (piece & (WHITE | BLACK))
	{
	case WHITE: ret += "White"; break;
	case BLACK: ret += "Black"; break;
	}
    switch (piece & (PAWN | KING | KNIGHT | BISHOP | ROOK | QUEEN))
	{
	case PAWN:   ret += " pawn";   break;
	case KING:   ret += " king";   break;
	case KNIGHT: ret += " knight"; break;
	case BISHOP: ret += " bishop"; break;
	case ROOK:   ret += " rook";   break;
	case QUEEN:  ret += " queen";  break;
	}

	return ret;
}

std::string Model::Board::toString() const
{
    std::string ret;
    
	int index = 0;
	int rankIndex = 0;
	int fileIndex = 0;
	int counter = 0;
	while (index < 91)
	{
		if (rankIndex == fileLengths[fileIndex])
		{
			if (counter > 0)
				ret += std::to_string(counter);
			ret += "/";
			counter = 0;
			rankIndex = 0;
			++fileIndex;
		}

		char piece;

		switch (typeOfIndex(index))
		{
		case PAWN:   piece = 'p'; break;
		case KING:   piece = 'k'; break;
		case KNIGHT: piece = 'n'; break;
		case BISHOP: piece = 'b'; break;
		case ROOK:   piece = 'r'; break;
		case QUEEN:  piece = 'q'; break;
		default:
			piece = ' ';
			break; 
		}

		if (colorOfIndex(index) == WHITE)
		{
			piece -= 'a' - 'A';
		}

		if (piece != ' ')
		{
			if (counter > 0)
				ret += std::to_string(counter);
			ret += piece;
			counter = 0;
		}
		else
		{
			++counter;
		}

		++rankIndex;
		++index;
	}

	if (counter > 0)
	{
		ret += std::to_string(counter);
	}

	ret += ' ';
    ret += whiteToMove ? 'w' : 'b';

    ret += ' ';
    if (enPassantTarget.has_value())
    {
        ret += toBoardCoord(enPassantTarget.value());
    }
    else
    {
        ret += '-';
    }

    ret += ' ';
    ret += std::to_string(movesUntilDraw);

    ret += ' ';
    ret += std::to_string((rounds + 1) / 2);

	return ret;
}

void Model::Board::loadFromString(const std::string& content)
{
    std::stringstream ss(content);

    std::string boardRep;
    char turnOf;
    std::string ep;

    ss >> boardRep;
    ss >> turnOf;
    ss >> ep;
    ss >> movesUntilDraw;
    ss >> rounds;

	// std::cout << boardRep << " ";
	// std::cout << turnOf << " ";
	// std::cout << ep << " ";
	// std::cout << movesUntilDraw << " ";
	// std::cout << rounds << "\n";

    board = std::vector<int>(91, 0);

	#pragma region Conversion
    int index = 0;
    int stringIndex = 0;
    while (index < 91)
    {
        char c = boardRep.at(stringIndex);
        if (c == '/')
        {
            ++stringIndex;
            c = boardRep.at(stringIndex);
        }

        if ('0' <= c && c <= '9')
        {
			char c2 = 0;
			if (static_cast<long long unsigned int>(stringIndex) < boardRep.length() - 1)
			{
				++stringIndex;
				c2 = boardRep.at(stringIndex);
			}
            if ('0' <= c2 && c2 <= '9')
            {
                index += int(c - '0') * 10 + int(c2 - '0');
            }
            else
            {
                index += (int)(c - '0');
            }
            continue;
        }

        switch (c)
        {
        case 'P': addPiece(index, WHITE | PAWN);   break;
        case 'p': addPiece(index, BLACK | PAWN);   break;
        case 'K': addPiece(index, WHITE | KING);   break;
        case 'k': addPiece(index, BLACK | KING);   break;
        case 'N': addPiece(index, WHITE | KNIGHT); break;
        case 'n': addPiece(index, BLACK | KNIGHT); break;
        case 'B': addPiece(index, WHITE | BISHOP); break;
        case 'b': addPiece(index, BLACK | BISHOP); break;
        case 'R': addPiece(index, WHITE | ROOK);   break;
        case 'r': addPiece(index, BLACK | ROOK);   break;
        case 'Q': addPiece(index, WHITE | QUEEN);  break;
        case 'q': addPiece(index, BLACK | QUEEN);  break;
        default:
            break;
        }

        ++index;
        ++stringIndex;
    }


    if (turnOf == 'w')
        whiteToMove = true;
    if (turnOf == 'b')
        whiteToMove = false;

    if (ep != "-")
    {
		int epTarget;

        char letter = ep.at(0);
		switch (letter)
		{
		case 'a': epTarget = 5;  break; 
		case 'b': epTarget = 12; break;
		case 'c': epTarget = 20; break; 
		case 'd': epTarget = 29; break;
		case 'e': epTarget = 39; break;
		case 'f': epTarget = 50; break;
		case 'g': epTarget = 60; break;
		case 'h': epTarget = 69; break;
		case 'i': epTarget = 77; break;
		case 'k': epTarget = 84; break;
		case 'l': epTarget = 90; break;
		default:
			break;
		}
	
		if (ep.length() == 2)
		{
			char num1 = ep.at(1);
			epTarget -= num1 - '1';
		}

		if (ep.length() == 3)
		{
			char num1 = ep.at(1);
			char num2 = ep.at(2);
			epTarget -= (num1 - '1') * 10 + num2 - '1';
		}
		
		enPassantTarget = epTarget;
    }
	else 
	{
		enPassantTarget = {};
	}
	#pragma endregion

	zobristKey = Util::Zobrist::calculateZobristKey(*this);

	zobristHistory.clear();
    moveHistory.clear();
	takenPiecesHistory.clear();
	enPassantTargetHistory.clear();
    
    newGameEvent.raise();
	turnChangedEvent.raise(whiteToMove);
	roundChangedEvent.raise(rounds);

	boardInfoChangedEvent.raise();
}

std::vector<std::string> Model::Board::generateSaveFileNames(const std::string& dir)
{
    namespace fs = std::filesystem;

	std::vector<std::string> ret;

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
			ret.push_back(name);
		}
	}

    return ret;
}

void Model::Board::newGame()
{
    piecePositions.clear();
	board = std::vector<int>(91, 0);

	addPiece(12, WHITE | PAWN);
	addPiece(19, WHITE | PAWN);
	addPiece(27, WHITE | PAWN);
	addPiece(36, WHITE | PAWN);
	addPiece(46, WHITE | PAWN);
	addPiece(57, WHITE | PAWN);
	addPiece(67, WHITE | PAWN);
	addPiece(76, WHITE | PAWN);
	addPiece(84, WHITE | PAWN);
	addPiece(20, WHITE | ROOK);
	addPiece(77, WHITE | ROOK);
	addPiece(29, WHITE | KNIGHT);
	addPiece(69, WHITE | KNIGHT);
	addPiece(48, WHITE | BISHOP);
	addPiece(49, WHITE | BISHOP);
	addPiece(50, WHITE | BISHOP);
	addPiece(39, WHITE | QUEEN);
	addPiece(60, WHITE | KING);

	addPiece(6,  BLACK | PAWN);
	addPiece(14, BLACK | PAWN);
	addPiece(23, BLACK | PAWN);
	addPiece(33, BLACK | PAWN);
	addPiece(44, BLACK | PAWN);
	addPiece(54, BLACK | PAWN);
	addPiece(63, BLACK | PAWN);
	addPiece(71, BLACK | PAWN);
	addPiece(78, BLACK | PAWN);
	addPiece(13, BLACK | ROOK);
	addPiece(70, BLACK | ROOK);
	addPiece(21, BLACK | KNIGHT);
	addPiece(61, BLACK | KNIGHT);
	addPiece(42, BLACK | BISHOP);
	addPiece(41, BLACK | BISHOP);
	addPiece(40, BLACK | BISHOP);
	addPiece(30, BLACK | QUEEN);
	addPiece(51, BLACK | KING);

	whiteToMove = true;
    movesUntilDraw = 100;
	rounds = 1;

	zobristHistory.clear();
	moveHistory.clear();
	takenPiecesHistory.clear();
	enPassantTargetHistory.clear();

	zobristKey = 0;

	boardInfoChangedEvent.raise();

	newGameEvent.raise();
	turnChangedEvent.raise(whiteToMove);
	roundChangedEvent.raise(rounds);
}

void Model::Board::emptyBoard()
{
	whiteKingIndex = 6;
	blackKingIndex = 84;
	for (int i = 0; i < 91; ++i)
	{
		removePiece(i);
	}
	rounds = 1;

	moveHistory.clear();
	takenPiecesHistory.clear();
	enPassantTargetHistory.clear();

	newGameEvent.raise();
	roundChangedEvent.raise(rounds);
	boardInfoChangedEvent.raise();
}

void Model::Board::saveGame(const std::string& saveName, const std::string& dir) const
{
    std::ofstream out;
	out.open(dir + "/" + saveName);

	if (out.is_open())
	{
		out << toString();
	}
	else 
	{
		std::cerr << "Could not open file: " << (dir + "/" + saveName) << "\n";
		return;
	}
	out.close();
}

void Model::Board::loadGame(const std::string& loadName, const std::string& dir)
{
    std::ifstream in;
    std::stringstream ss;
	in.open(dir + "/" + loadName);
	if (in.is_open())
	{
        std::string s;
		std::getline(in, s);
		ss << s;
	}
	else 
	{
		std::cerr << "Could not open file: " << (dir + "/" + loadName) << "\n";
		return;
	}
	in.close();

    loadFromString(ss.str());
}

void Model::Board::deleteGame(const std::string& saveName, const std::string& dir) const
{
    namespace fs = std::filesystem;
	for (auto& entry : fs::directory_iterator(dir))
	{
		std::string name = entry.path().filename().string();
		name.erase(name.find('.'))
			.erase(0, 0);
		if (name == saveName)
		{
			std::remove(entry.path().string().c_str());
		}
	}
}
