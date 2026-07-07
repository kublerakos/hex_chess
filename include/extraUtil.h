#ifndef EXTRAUTIL_H
#define EXTRAUTIL_H

#include <iostream>
#include <vector>
#include <set>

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

template<class T1, class T2>
std::ostream& operator<<(std::ostream& os, std::pair<T1, T2> pair)
{
	return os << "(" << pair.first << ", " << pair.second << ")";
}

#endif