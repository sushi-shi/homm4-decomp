#include "va.h"

#include "editor_campaign.h"

#include <vector>

#include "campaign_editor_strings.h"
#include "compressed_filter.h"
#include "map_version.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"

namespace
{
	int const k_campaign_version = k_campaign_version_with_position_choice;

	// Goes to another place of the stream and, at its end, back to the place where the stream was.
	class t_position_restorer : private t_uncopyable
	{
	public:
		t_position_restorer(std::streambuf& stream, std::streampos pos,
		                    std::ios::openmode mode = std::ios::in | std::ios::out)
			: m_stream(stream), m_pos(stream.pubseekoff(0, std::ios::cur, mode)), m_mode(mode)
		{
			stream.pubseekpos(pos, mode);
		}
		~t_position_restorer();

	private:
		std::streambuf&    m_stream;
		std::streampos     m_pos;
		std::ios::openmode m_mode;
	};

	VA(0x0056e7f0, 0x2c)
	t_position_restorer::~t_position_restorer()
	{
		m_stream.pubseekpos(m_pos, m_mode);
	}
}

VA(0x0056e820, 0x7)
t_editor_campaign::~t_editor_campaign()
{
}

VA(0x0056e850, 0x7e)
t_editor_single_scenario_campaign::t_editor_single_scenario_campaign(t_editor_adventure_map const& map)
	: m_map(new t_editor_adventure_map(map))
{
	m_map->reset_carryover_artifacts();
}

VA(0x0056e8f0, 0x76)
t_editor_single_scenario_campaign::t_editor_single_scenario_campaign(int size, int num_levels)
	: m_map(new t_editor_adventure_map(size, num_levels))
{
}

VA(0x0056e970, 0xce)
t_editor_single_scenario_campaign::t_editor_single_scenario_campaign(std::streambuf& stream)
{
	try
	{
		t_inflate_filter filter(stream);

		m_map.reset(new t_editor_adventure_map(filter));
	}
	catch (t_inflate_filter::t_data_error const&)
	{
		throw t_load_failure();
	}
}

VA(0x0056ea60, 0x4e)
t_editor_single_scenario_campaign::~t_editor_single_scenario_campaign()
{
}

// Evidence: the two accept functions of both classes are folded with others of the same code.
void t_editor_single_scenario_campaign::accept(t_editor_campaign_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_single_scenario_campaign::accept(t_editor_campaign_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x0056eab0, 0x6)
t_editor_adventure_map& t_editor_single_scenario_campaign::get_map(int map_id)
{
	return *m_map;
}

t_editor_adventure_map const& t_editor_single_scenario_campaign::get_map(int map_id) const
{
	return *m_map;
}

VA(0x0056eac0, 0x6)
int t_editor_single_scenario_campaign::get_map_count() const
{
	return 1;
}

VA(0x0056ead0, 0x5)
int t_editor_single_scenario_campaign::get_map_id(int position) const
{
	return k_only_map;
}

int t_editor_single_scenario_campaign::get_map_position(int map_id) const
{
	return 0;
}

VA(0x0056eae0, 0x8b)
bool t_editor_single_scenario_campaign::write(std::streambuf& stream) const
{
	t_deflate_filter filter(stream);

	return m_map->write(filter) && filter.close() != EOF;
}

class t_editor_multi_scenario_campaign::t_impl
{
public:
	struct t_map_info
	{
		t_shared_ptr<t_editor_adventure_map> map; // none: the number is free
		int                                  position;
	};

	// Evidence: m_is_name_set is cleared twice, before m_description is built and behind it.
	t_impl()
		: m_is_name_set(false)
	{
		m_has_carryin = false;
		m_has_carryout = false;
		m_is_name_set = false;
		m_name = k_new_campaign_name;
	}

	// Moves a map in the order.
	void move(int position, int new_position)
	{
		int const   map_id = m_map_ids[position];
		t_map_info& info = m_map_info[map_id];

		info.position = new_position;
		m_map_ids[new_position] = map_id;
	}

	std::string                m_name;
	bool                       m_is_name_set;
	std::string                m_description;
	// A map keeps its number when it moves to another place in the campaign. The two lists lead
	// from one to the other:
	//
	//   m_map_ids               2  0  3        the numbers, by the places 0 to 2
	//   m_map_info.position     1  -  0  2     the places, by the numbers 0 to 3; 1 is free
	std::vector<t_map_info>    m_map_info; // by the numbers of the maps
	std::vector<int>           m_map_ids;  // in the order in which they are played
	bool                       m_has_carryin;
	t_string_vector            m_carryin_campaigns;
	bool                       m_has_carryout;
	t_campaign_position_choice m_choice;
}; // SIZE(t_editor_multi_scenario_campaign::t_impl, 0x164)

VA(0x0056eb90, 0x1bc)
t_editor_multi_scenario_campaign::t_editor_multi_scenario_campaign(int size, int num_levels)
	: m_impl(new t_impl)
{
	insert_map(t_editor_adventure_map(size, num_levels), 0, allocate_map_id());
}

VA(0x0056ed50, 0x5ba)
t_editor_multi_scenario_campaign::t_editor_multi_scenario_campaign(std::streambuf& stream)
	: m_impl(new t_impl)
{
	t_impl& impl = *m_impl;

	try
	{
		int const version = get<unsigned short>(stream);

		if (version < 0 || version > k_campaign_version)
			throw t_load_failure();
		if (!read_string16(stream, impl.m_name))
			throw t_load_failure();
		impl.m_is_name_set = true;
		if (version >= k_campaign_version_with_description && !read_string16(stream, impl.m_description))
			throw t_load_failure();
		if (version < k_campaign_version_with_carryover)
		{
			impl.m_has_carryin = false;
			impl.m_has_carryout = false;
		}
		else
		{
			impl.m_has_carryin = get<bool>(stream);
			if (impl.m_has_carryin)
			{
				if (!::read(stream, impl.m_carryin_campaigns))
					throw t_load_failure();
			}
			impl.m_has_carryout = get<bool>(stream);
		}
		if (version < k_campaign_version_with_position_choice)
			impl.m_choice.clear();
		else if (!impl.m_choice.read(stream))
			throw t_load_failure();

		int               map_count = get<unsigned short>(stream);
		std::vector<long> map_lengths(map_count);
		int               i;

		for (i = 0; i < map_count; i++)
			map_lengths[i] = get<unsigned long>(stream);
		impl.m_map_ids.resize(map_count);
		impl.m_map_info.resize(map_count);

		std::streampos start = stream.pubseekoff(0, std::ios::cur);

		for (i = 0; i < map_count; i++)
		{
			impl.m_map_ids[i] = i;
			impl.m_map_info[i].position = i;
			stream.pubseekpos(start);
			try
			{
				t_inflate_filter filter(stream);

				impl.m_map_info[i].map = new t_editor_adventure_map(filter);
			}
			catch (t_inflate_filter::t_data_error const&)
			{
				throw t_load_failure();
			}
			start += map_lengths[i];
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_load_failure();
	}
}

VA(0x0056f350, 0x128)
t_editor_multi_scenario_campaign::~t_editor_multi_scenario_campaign()
{
}

void t_editor_multi_scenario_campaign::accept(t_editor_campaign_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_multi_scenario_campaign::accept(t_editor_campaign_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x0056f480, 0xd8)
int t_editor_multi_scenario_campaign::allocate_map_id()
{
	t_impl&   impl = *m_impl;
	int const count = impl.m_map_info.size();
	int       map_id;

	for (map_id = 0; map_id < count; map_id++)
		if (impl.m_map_info[map_id].map.get() == NULL)
			return map_id;
	impl.m_map_info.push_back(t_impl::t_map_info());
	return map_id;
}

VA(0x0056f560, 0xa6)
void t_editor_multi_scenario_campaign::clear_carryin()
{
	t_impl& impl = *m_impl;

	impl.m_has_carryin = false;
	impl.m_carryin_campaigns.clear();
}

VA(0x0056f610, 0x8)
void t_editor_multi_scenario_campaign::clear_carryout()
{
	m_impl->m_has_carryout = false;
}

VA(0x0056f620, 0x7)
t_string_vector const& t_editor_multi_scenario_campaign::get_carryin_campaigns() const
{
	return m_impl->m_carryin_campaigns;
}

VA(0x0056f630, 0x7)
t_campaign_position_choice const& t_editor_multi_scenario_campaign::get_choice() const
{
	return m_impl->m_choice;
}

std::string const& t_editor_multi_scenario_campaign::get_description() const
{
	return m_impl->m_description;
}

VA(0x0056f640, 0x14)
t_editor_adventure_map& t_editor_multi_scenario_campaign::get_map(int map_id)
{
	return *m_impl->m_map_info[map_id].map;
}

t_editor_adventure_map const& t_editor_multi_scenario_campaign::get_map(int map_id) const
{
	return *m_impl->m_map_info[map_id].map;
}

VA(0x0056f660, 0x19)
int t_editor_multi_scenario_campaign::get_map_count() const
{
	return m_impl->m_map_ids.size();
}

VA(0x0056f680, 0x10)
int t_editor_multi_scenario_campaign::get_map_id(int position) const
{
	return m_impl->m_map_ids[position];
}

VA(0x0056f690, 0x14)
int t_editor_multi_scenario_campaign::get_map_position(int map_id) const
{
	return m_impl->m_map_info[map_id].position;
}

std::string const& t_editor_multi_scenario_campaign::get_name() const
{
	return m_impl->m_name;
}

VA(0x0056f6b0, 0x7)
bool t_editor_multi_scenario_campaign::has_carryin() const
{
	return m_impl->m_has_carryin;
}

VA(0x0056f6c0, 0x7)
bool t_editor_multi_scenario_campaign::has_carryout() const
{
	return m_impl->m_has_carryout;
}

VA(0x0056f6d0, 0x1a1)
void t_editor_multi_scenario_campaign::insert_map(t_editor_adventure_map const& map, int position, int map_id)
{
	t_impl&                              impl = *m_impl;
	t_shared_ptr<t_editor_adventure_map> new_map(new t_editor_adventure_map(map));
	int                                  i = impl.m_map_ids.size();

	impl.m_map_ids.push_back(0);
	for (; i > position; i--)
		impl.move(i - 1, i);
	impl.m_map_ids[position] = map_id;

	t_impl::t_map_info& info = impl.m_map_info[map_id];

	info.map = new_map;
	info.position = position;
}

VA(0x0056f880, 0x7)
bool t_editor_multi_scenario_campaign::is_name_set() const
{
	return m_impl->m_is_name_set;
}

// The caller skips moves to the current position. Both loops shift at least one map.
//
// Evidence: t_move_map_action checks the positions at 0x4689e0.
VA(0x0056f890, 0x82)
void t_editor_multi_scenario_campaign::move_map(int map_id, int new_position)
{
	t_impl&             impl = *m_impl;
	t_impl::t_map_info& info = impl.m_map_info[map_id];
	int                 position = info.position;

	if (position < new_position)
	{
		do
		{
			impl.move(position + 1, position);
			position++;
		} while (position < new_position);
	}
	else
	{
		do
		{
			impl.move(position - 1, position);
			position--;
		} while (position > new_position);
	}
	impl.m_map_ids[new_position] = map_id;
	info.position = new_position;
}

VA(0x0056f920, 0xb8)
void t_editor_multi_scenario_campaign::remove_map(int map_id)
{
	t_impl&             impl = *m_impl;
	t_impl::t_map_info& info = impl.m_map_info[map_id];
	int                 position = info.position;
	int const           last = impl.m_map_ids.size() - 1;

	for (; position < last; position++)
		impl.move(position + 1, position);
	impl.m_map_ids.pop_back();
	info.map = NULL;
}

VA(0x0056f9e0, 0x1b3)
void t_editor_multi_scenario_campaign::set_carryin(t_string_vector const& campaigns)
{
	t_impl& impl = *m_impl;

	impl.m_has_carryin = true;
	impl.m_carryin_campaigns = campaigns;
}

VA(0x0056fba0, 0x8)
void t_editor_multi_scenario_campaign::set_carryout()
{
	m_impl->m_has_carryout = true;
}

VA(0x0056fbb0, 0x1f9)
void t_editor_multi_scenario_campaign::set_choice(t_campaign_position_choice const& choice)
{
	m_impl->m_choice = choice;
}

VA(0x0056fdb0, 0x134)
void t_editor_multi_scenario_campaign::set_description(std::string const& description)
{
	m_impl->m_description = description;
}

VA(0x0056fef0, 0x154)
void t_editor_multi_scenario_campaign::set_name(std::string const& name, bool is_set)
{
	t_impl& impl = *m_impl;

	impl.m_name = name;
	impl.m_is_name_set = is_set;
}

// A campaign of several maps in the file. Each map is compressed for itself, so its length is known
// only behind it:
//
//   version | name | description | carry-in, [names] | carry-out | position choice | count
//
//   +----------+----------+-----+-------+-------+-----
//   | length 0 | length 1 | ... | map 0 | map 1 | ...
//   +----------+----------+-----+-------+-------+-----
//        ^          ^               |       |
//        +----------|---------------+       |
//                   +-----------------------+
//
// The lengths are zeros at first and get their numbers when all maps are written. They have four
// bytes each, the version and the count two.
VA(0x00570050, 0x437)
bool t_editor_multi_scenario_campaign::write(std::streambuf& stream) const
{
	t_impl const& impl = *m_impl;

	try
	{
		put<unsigned short>(stream, k_campaign_version);
		if (!write_string16(stream, impl.m_name) || !write_string16(stream, impl.m_description))
			return false;
		put<bool>(stream, impl.m_has_carryin);
		if (impl.m_has_carryin && !::write(stream, impl.m_carryin_campaigns))
			return false;
		put<bool>(stream, impl.m_has_carryout);
		if (!impl.m_choice.write(stream))
			return false;

		int const map_count = impl.m_map_ids.size();

		put<unsigned short>(stream, map_count);

		std::streampos lengths_pos = stream.pubseekoff(0, std::ios::cur);
		int            i;

		// Reserve the length table and fill it in after compressing all maps.
		for (i = 0; i < map_count; i++)
			put<int>(stream, 0);

		std::vector<long> map_lengths(map_count);

		i = 0;

		std::streampos start = stream.pubseekoff(0, std::ios::cur);

		while (true)
		{
			t_editor_adventure_map const& map = *impl.m_map_info[impl.m_map_ids[i]].map;

			// Close and destroy the compressor before measuring this map.
			{
				t_deflate_filter filter(stream);

				if (!map.write(filter) || filter.close() == EOF)
					return false;
			}

			std::streampos end = stream.pubseekoff(0, std::ios::cur);

			map_lengths[i] = end - start;
			i++;
			if (i >= map_count)
				break;
			start = end;
		}

		t_position_restorer restorer(stream, lengths_pos);

		for (i = 0; i < map_count; i++)
			put<int>(stream, map_lengths[i]);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
