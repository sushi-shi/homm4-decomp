#ifndef GREATEST_COMMON_DIVISOR_H
#define GREATEST_COMMON_DIVISOR_H

template <class t_type>
inline t_type greatest_common_divisor(t_type left, t_type right)
{
	if (left < 0)
		left = -left;
	if (right < 0)
		right = -right;
	while (right != 0)
	{
		t_type remainder = left % right;

		left = right;
		right = remainder;
	}
	return left;
}

template <class t_type>
inline t_type least_common_multiple(t_type left, t_type right)
{
	return left * (right / greatest_common_divisor(left, right));
}

#endif
