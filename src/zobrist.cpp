#include <zobrist.h>
#include <fstream>
#include <random>
#include <cstdlib>
#include <iostream>
#include <assert.h>

namespace Util{
    Zobrist::ull Zobrist::pieces[91][8][2];
    Zobrist::ull Zobrist::ep[12];
    Zobrist::ull Zobrist::side;

    std::mt19937_64 Zobrist::random64Bit{ std::random_device()() };

    void Zobrist::init()
    {
        std::vector<ull> randomNumbers = readRandomNumbers();
        assert(randomNumbers.size() == randomNumCount);

        for (int i = 0; i < 91; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                int index = i * 16 + j * 2;
                pieces[i][j][0] = randomNumbers.at(index);
                pieces[i][j][1] = randomNumbers.at(index + 1);
            }
        }

        for (int i = 0; i < 12; ++i)
        {
            ep[i] = randomNumbers.at(91 * 8 * 2 + i);
        }

        side = randomNumbers.at(91 * 8 * 2 + 12);
    }

    std::vector<Zobrist::ull> Zobrist::readRandomNumbers()
    {
        std::ifstream in(path);

        std::vector<ull> ret;
        ret.reserve(randomNumCount);
        assert(ret.size() == 0);

        if (in.is_open())
        {
            ull num;
            for (int i = 0; i < 91; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    in >> num; // white
                    ret.push_back(num);
                    in >> num; // black
                    ret.push_back(num);
                }
            }

            for (int i = 0; i < 12; ++i)
            {
                in >> num; // ep index
                ret.push_back(num);
            }

            in >> num; // side
            ret.push_back(num);
        }
        else
        {
            std::cerr << "zinit file not found!\n";
            writeRandomNumbers();
            return readRandomNumbers();
        }

        in.close();

        return ret;
    }

    std::string Zobrist::toString()
    {
        std::string ret = "";
        for (int i = 0; i < 91; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                ret += std::to_string(pieces[i][j][0]) + " ";
                ret += std::to_string(pieces[i][j][1]) + " ";
            }
            ret += "\n";
        }
        ret += "#################\n";

        for (int i = 0; i < 12; ++i)
        {
            ret += std::to_string(ep[i]) + " ";
        }

        ret += "################\n";
        ret += std::to_string(side);

        return ret;
    }

    void Zobrist::writeRandomNumbers()
    {
        std::ofstream out(path);

        if (out.is_open())
        {
            for (int i = 0; i < randomNumCount; ++i)
            {
                out << random64Bit() << " ";
            }
        }
        std::cout << "Written random numbers to " << path << "\n";
    }

    Zobrist::ull Zobrist::calculateZobristKey(const Model::Board& board)
    {
        ull key = 0;

        for (int i = 0; i < 91; ++i)
        {
            if (board.isOccupied(i))
            {
                int type = board.typeOfIndex(i);
                int color = board.colorOfIndex(i) == Model::Color::WHITE ? 0 : 1;

                key ^= pieces[i][type][color];
            }
        }

        auto epIndex = board.getEnPassantTarget();
        if (epIndex.has_value())
        {
            int index = epIndex.value();
            int fileCount = 0;
            while (index >= board.fileLengths[fileCount])
            {
                index -= board.fileLengths[fileCount];
                ++fileCount;
            }

            key ^= ep[index + 1];
        }
        else
        {
            key ^= ep[0];
        }

        if (board.getCurrentColor() == Model::Color::BLACK)
        {
            key ^= side;
        }

        return key;
    }
}
