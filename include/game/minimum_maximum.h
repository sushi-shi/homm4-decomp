// The smaller and the larger of two values.
//
// Evidence: the debug map has the names; the header's name is ours.
#ifndef MINIMUM_MAXIMUM_H
#define MINIMUM_MAXIMUM_H

template <class t_type>
inline t_type const& maximum(t_type const& left, t_type const& right)
{
	return left < right ? right : left;
}

template <class t_type>
inline t_type const& minimum(t_type const& left, t_type const& right)
{
	return right < left ? right : left;
}

#endif
