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

	// True if it is less for every material. So a < b and b <= a can both be false.
	bool operator<(t_material_array const& other) const
	{
		int const* ptr = m_data;
		int const* other_ptr = other.get();
		int        count = k_material_count;

		while (count--)
		{
			if (*ptr++ >= *other_ptr++)
				return false;
		}
		return true;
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
		return !(*this <= other);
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

	bool read(std::streambuf& stream)
	{
		int i;

		for (i = 0; i < k_material_count; i++)
			m_data[i] = ::get<int>(stream);
		return true;
	}
	bool write(std::streambuf& stream) const
	{
		int i;

		for (i = 0; i < k_material_count; i++)
			put(stream, m_data[i]);
		return true;
	}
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
