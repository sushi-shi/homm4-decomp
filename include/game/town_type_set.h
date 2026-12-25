// A set of kinds of towns. A file has a version in front of it.
#ifndef TOWN_TYPE_SET_H
#define TOWN_TYPE_SET_H

#include <bitset>
#include <streambuf>

#include "town_type.h"

class t_town_type_set : public std::bitset<k_town_type_count>
{
private:
	typedef std::bitset<k_town_type_count> t_base;

public:
	t_town_type_set()
	{
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	t_town_type_set& operator=(std::bitset<k_town_type_count> const& other)
	{
		t_base::operator=(other);
		return *this;
	}
}; // SIZE(t_town_type_set, 0x4)

#endif
