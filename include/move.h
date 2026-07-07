#ifndef MOVE_H
#define MOVE_H

#include <iosfwd>

namespace Model
{
struct Move {
    enum Flag {
        NONE,
        DOUBLE,
        EN_PASSANT,
        PROMOTE_TO_KNIGHT,
        PROMOTE_TO_BISHOP,
        PROMOTE_TO_ROOK,
        PROMOTE_TO_QUEEN
    };

	int sourceIndex;
	int targetIndex;
	Flag moveFlag;

	Move()
		: sourceIndex(0)
		, targetIndex(0)
		, moveFlag(NONE)
	{}

	Move(int source, int target, int flag = NONE)
		: sourceIndex(source)
		, targetIndex(target)
		, moveFlag((Flag)flag)
	{}

    inline bool isPromotion() const
    {
        return moveFlag == PROMOTE_TO_KNIGHT
            || moveFlag == PROMOTE_TO_BISHOP
            || moveFlag == PROMOTE_TO_ROOK
            || moveFlag == PROMOTE_TO_QUEEN;
    }

	inline bool isInvalid() const
	{
		return sourceIndex == targetIndex
			&& 0 <= sourceIndex && sourceIndex < 91
			&& 0 <= targetIndex && targetIndex < 91;
	}

	friend std::ostream& operator<<(std::ostream& os, const Move& move);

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
}

#endif