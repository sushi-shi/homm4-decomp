// A fixed number of integers that are added and compared as one value.
#ifndef INT_ARRAY_H
#define INT_ARRAY_H

template <int t_size>
class t_int_array
{
public:
	t_int_array()
	{
		set(0);
	}

	// How many of them are not zero.
	int get_count() const
	{
		int        result = 0;
		int const* ptr = m_data;
		int        count = t_size;

		while (count--)
		{
			if (*ptr++ != 0)
				result++;
		}
		return result;
	}
	int get_sum() const
	{
		int const* ptr = m_data;
		int        result = 0;
		int        count = t_size;

		while (count--)
			result += *ptr++;
		return result;
	}
	int operator[](int index) const
	{
		return m_data[index];
	}
	int& operator[](int index)
	{
		return m_data[index];
	}
	int const* get() const
	{
		return m_data;
	}

	t_int_array& operator+=(t_int_array const& other)
	{
		int*       ptr = m_data;
		int const* other_ptr = other.m_data;
		int        count = t_size;

		while (count--)
			*ptr++ += *other_ptr++;
		return *this;
	}
	t_int_array& operator-=(t_int_array const& other)
	{
		int*       ptr = m_data;
		int const* other_ptr = other.m_data;
		int        count = t_size;

		while (count--)
			*ptr++ -= *other_ptr++;
		return *this;
	}
	t_int_array& operator*=(int factor)
	{
		int* ptr = m_data;
		int  count = t_size;

		while (count--)
			*ptr++ *= factor;
		return *this;
	}
	void set(int value)
	{
		int* ptr = m_data;
		int  count = t_size;

		while (count--)
			*ptr++ = value;
	}

protected:
	int m_data[t_size];
};

#endif
