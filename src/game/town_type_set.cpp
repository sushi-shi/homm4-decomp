#include "precompiled.h"

#include "town_type_set.h"

#include "streambuf_bitset.h"

i32 const k_town_type_set_version = 0;

bool t_town_type_set::read(std::streambuf& stream)
{
	u8 version = get<u8>(stream);

	if (version > k_town_type_set_version)
		return false;
	*this = get_bitset<k_town_type_count>(stream);
	return true;
}

bool t_town_type_set::write(std::streambuf& stream) const
{
	put<u8>(stream, k_town_type_set_version);
	put_bitset(stream, *this);
	return true;
}
