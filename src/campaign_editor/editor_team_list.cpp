#include "editor_team_list.h"

#include "streambuf_bitset.h"
#include "streambuf_operators.h"

// Ours, not proven: without a function between them, the set's constructor
// is copied into get_bitset.
template <size_t t_size>
inline std::streambuf& operator>>(std::streambuf& stream, std::bitset<t_size>& value)
{
	value = get_bitset<t_size>(stream);
	return stream;
}

namespace
{
	unsigned short const k_version = 0;
}

bool t_editor_team_list::read(std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_version)
		return false;
	clear();

	unsigned char count = get<unsigned char>(stream);

	while (count != 0)
	{
		std::bitset<k_max_players> team;

		stream >> team;
		push_back(team);
		--count;
	}
	return true;
}

bool t_editor_team_list::write(std::streambuf& stream) const
{
	put(stream, k_version);
	put<unsigned char>(stream, size());
	for (const_iterator team = begin(); team != end(); ++team)
		put_bitset(stream, *team);
	return true;
}
