// The smaller and the larger one of two numbers.
#ifndef MINIMUM_H
#define MINIMUM_H

inline unsigned int const& maximum(unsigned int const& left, unsigned int const& right)
{
	return left < right ? right : left;
}



inline unsigned int const& minimum(unsigned int const& left, unsigned int const& right)
{
	return right < left ? right : left;
}

#endif
