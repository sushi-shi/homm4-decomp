#include "precompiled.h"

#include "town_type_set.h"

#include "streambuf_bitset.h"

int const k_town_type_set_version = 0;

bool t_town_type_set::read(std::streambuf& stream)
{
	unsigned char version = get<unsigned char>(stream);

	if (version > k_town_type_set_version)
		return false;
	*this = get_bitset<k_town_type_count>(stream);
	return true;
}

bool t_town_type_set::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, k_town_type_set_version);
	put_bitset(stream, *this);
	return true;
}
