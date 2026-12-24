#include "precompiled.h"

#include "town_type_set.h"

#include "streambuf_bitset.h"
#include "va.h"

int const k_town_type_set_version = 0;

VA(0x008a9c50, 0xd1)
bool t_town_type_set::read(std::streambuf& stream)
{
	unsigned char version = get<unsigned char>(stream);

	if (version > k_town_type_set_version)
		return false;
	*this = get_bitset<k_town_type_count>(stream);
	return true;
}

VA(0x008a9d30, 0xb7)
bool t_town_type_set::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, k_town_type_set_version);
	put_bitset(stream, *this);
	return true;
}
