// An amount of each material: a price, an income or what a player owns.
#ifndef MATERIAL_ARRAY_H
#define MATERIAL_ARRAY_H

#include <streambuf>

#include "int_array.h"
#include "material.h"
#include "streambuf_operators.h"

class t_material_array : public t_int_array<k_material_count>
{
public:
	t_material_array()
	{
	}

	// True if there is less of any material. So a < b and b < a can both be true.
	bool operator<(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;

		while (count--)
		{
			if (*ptr++ < *other_ptr++)
				return true;
		}
		return false;
	}
	bool operator<=(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;

		while (count--)
		{
			if (*ptr++ > *other_ptr++)
				return false;
		}
		return true;
	}
	bool operator>(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;

		while (count--)
		{
			if (*ptr++ <= *other_ptr++)
				return false;
		}
		return true;
	}
	// True if it is at least as much for every material.
	bool operator>=(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;

		while (count--)
		{
			if (*ptr++ < *other_ptr++)
				return false;
		}
		return true;
	}

	// How many times other can be paid with this.
	int operator/(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;
		int        result = 1000000000;

		while (count--)
		{
			if (*other_ptr > 0)
			{
				int quotient = *ptr / *other_ptr;

				if (quotient < result)
					result = quotient;
				if (result == 0)
					return 0;
			}
			ptr++;
			other_ptr++;
		}
		return result;
	}

	t_material_array& operator+=(t_material_array const& other)
	{
		t_int_array<k_material_count>::operator+=(other);
		return *this;
	}
	t_material_array& operator-=(t_material_array const& other)
	{
		t_int_array<k_material_count>::operator-=(other);
		return *this;
	}

	// Both in player.cpp.
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

inline t_material_array operator+(t_material_array left, t_material_array const& right)
{
	left += right;
	return left;
}

inline t_material_array operator-(t_material_array left, t_material_array const& right)
{
	left -= right;
	return left;
}

inline t_material_array operator*(t_material_array materials, int factor)
{
	materials *= factor;
	return materials;
}

#endif
