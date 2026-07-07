#include <move.h>
#include <iostream>

namespace Model
{
    std::ostream& operator<<(std::ostream& os, const Model::Move& move)
    {
        return os << move.sourceIndex << " -> " << move.targetIndex << " (" << move.moveFlag << ")";
    }
}