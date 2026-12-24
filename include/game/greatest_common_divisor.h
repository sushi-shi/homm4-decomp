#ifndef GREATEST_COMMON_DIVISOR_H
#define GREATEST_COMMON_DIVISOR_H

inline int greatest_common_divisor(int left, int right)
{
	if (left < 0)
		left = -left;
	if (right < 0)
		right = -right;
	while (right != 0)
	{
		int remainder = left % right;

		left = right;
		right = remainder;
	}
	return left;
}

inline int least_common_multiple(int left, int right)
{
	int divisor = greatest_common_divisor(left, right);

	return right / divisor * left;
}

#endif
