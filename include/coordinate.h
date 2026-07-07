#ifndef COORDINATE_H
#define COORDINATE_H

#include <set>
#include <map>
#include <iosfwd>
#include <math.h>

namespace Util
{
class Coordinate
{
private:
    int x;
    int y;
    int z;

public:
    Coordinate()
        : x(0)
        , y(0)
        , z(0)
    {}

    Coordinate(int x_, int y_, int z_)
        : x(x_)
        , y(y_)
        , z(z_)
    {}

    static const std::map<int, Coordinate> indexToCoordMap;
    static const std::map<Coordinate, int> coordToIndexMap;

    inline bool isValid()
    {
        return abs(x) <= 5 
            && abs(y) <= 5 
            && abs(z) <= 5 
            && abs(x) + abs(y) + abs(z) <= 10
            && x + y + z == 0;
    }

    static inline int toIndex(const Coordinate& coord)
    {
        return coordToIndexMap.at(coord);
    }

    static inline const Coordinate& toCoordinate(int index)
    {
        return indexToCoordMap.at(index);
    }

    friend std::ostream& operator<<(std::ostream& os, const Coordinate& coord);

    inline bool operator<(const Coordinate& rhs) const
	{
		return (x == rhs.x ? (y == rhs.y ? z < rhs.z : y < rhs.y) : x < rhs.x);
	}

    inline bool operator==(const Coordinate& rhs) const
    {
        return 
            x == rhs.x &&
            y == rhs.y &&
            z == rhs.z;
    }

    inline bool operator!=(const Coordinate& rhs) const
    {
        return (*this == rhs);
    }

    inline Coordinate& operator+=(const Coordinate& rhs)
    {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }

    inline Coordinate operator+(const Coordinate& rhs) const
    {
        return {x + rhs.x, y + rhs.y, z + rhs.z};
    }

    inline Coordinate& operator*(const int& scalar)
    {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }

    inline Coordinate operator-()
    {
        return {-x, -y, -z};
    }

    inline Coordinate& operator-=(const Coordinate& rhs)
    {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }

    inline Coordinate operator-(const Coordinate& rhs) const
    {
        return {x - rhs.x, y - rhs.y, z - rhs.z};
    }
};
}

#endif