// The smaller and the larger one of two numbers.
#ifndef MINIMUM_H
#define MINIMUM_H

inline unsigned int const& maximum(unsigned int const& left, unsigned int const& right)
{
	return left > right ? left : right;
}

inline unsigned int const& minimum(unsigned int const& left, unsigned int const& right)
{
	return left < right ? left : right;
}

#endif
