#include "precompiled.h"

// Ours, not proven: <assert.h> for the assert() below.
#include <assert.h>
#include <fstream>
#include <iostream>
#include <string.h>
#include <time.h>

#include "campaign_file_header.h"

#include "campaign_file.h"
#include "compressed_filter.h"
#include "cross_campaign_carryover.h"
#include "external_string.h"
#include "keyword_replacer.h"
#include "pointer_cache.h"
#include "resource_file_dir.h"
#include "resource_directory.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "windows_game.h"
#include "platform/file.h"

namespace
{
	t_external_string const k_text_retry_carryout_save("campaign.retry_carryout_save_text");
	t_external_string const k_text_carryout_data_save_failed("campaign.carryout_data_save_failed");

	// Between the name of the folder and the name of the campaign, in the names of the
	// resources of carryover.dat.
	std::string const k_internal_prefix = "internal.";
	// Unused.
	std::string const k_external_prefix = "external.";

	char const k_carryover_file_name[] = "data/carryover.dat";
	char const k_signature[] = "H4CAMPAIGN";

	i32 const k_signature_length = sizeof(k_signature) - 1;
	i32 const k_minimum_version = 21;
	i32 const k_current_version = 22;

	class t_campaign_file_opener : private t_campaign_file_ref_accessor
	{
	public:
		std::unique_ptr<std::streambuf> operator()(t_campaign_file_ref const& ref);

	private:
		static std::string get_resource_name(t_standard_campaign_id id);

		virtual void access(std::string const& file_name);
		virtual void access(t_standard_campaign_id id);
		void         open_file(std::string const& file_name);
		void         open_resource(std::string const& name);

		t_owned_ptr<std::streambuf> m_stream;
	};
}

// The name of the resource with a campaign that comes with the game. There are three groups,
// "campaign", "storm_campaign" and "wow_campaign"; the tutorial is the exception and stands
// among the single maps. Empty for any other number.
std::string t_campaign_file_opener::get_resource_name(t_standard_campaign_id id)
{
	std::string result;
	char const* name;

	switch (id)
	{
		case k_standard_campaign_order:
			name = "campaign.order_campaign";
			break;
		case k_standard_campaign_might:
			name = "campaign.might_campaign";
			break;
		case k_standard_campaign_life:
			name = "campaign.life_campaign";
			break;
		case k_standard_campaign_death:
			name = "campaign.death_campaign";
			break;
		case k_standard_campaign_nature:
			name = "campaign.nature_campaign";
			break;
		case k_standard_campaign_chaos:
			name = "campaign.chaos_campaign";
			break;
		case k_standard_campaign_tutorial:
			name = "single.tutorial";
			break;
		case k_standard_campaign_death_life:
			name = "storm_campaign.death-life";
			break;
		case k_standard_campaign_order_chaos:
			name = "storm_campaign.chaosorder";
			break;
		case k_standard_campaign_archmage:
			name = "storm_campaign.archmage";
			break;
		case k_standard_campaign_dogwoggle:
			name = "storm_campaign.dogwoggle campaign";
			break;
		case k_standard_campaign_bard:
			name = "storm_campaign.bard";
			break;
		case k_standard_campaign_gathering_storm:
			name = "storm_campaign.gatheringstorm";
			break;
		case k_standard_campaign_erutan_nature:
			name = "wow_campaign.erutan_nature";
			break;
		case k_standard_campaign_mongo_might:
			name = "wow_campaign.mongo_might";
			break;
		case k_standard_campaign_mysterio_order:
			name = "wow_campaign.mysterio_order";
			break;
		case k_standard_campaign_spazz_chaos:
			name = "wow_campaign.spazz_chaos";
			break;
		case k_standard_campaign_tarkin_death:
			name = "wow_campaign.tarkin_death";
			break;
		case k_standard_campaign_winds_of_war:
			name = "wow_campaign.winds_of_war";
			break;
		default:
			return "";
	}
	result += name;
	return result;
}

std::unique_ptr<std::streambuf> t_campaign_file_opener::operator()(t_campaign_file_ref const& ref)
{
	ref.accept(*this);
	std::unique_ptr<std::streambuf> result(m_stream.release());

	return result;
}

void t_campaign_file_opener::access(std::string const& file_name)
{
	open_file(file_name);
}

void t_campaign_file_opener::access(t_standard_campaign_id id)
{
	open_resource(get_resource_name(id));
}

void t_campaign_file_opener::open_file(std::string const& file_name)
{
	t_owned_ptr<std::filebuf> stream(new std::filebuf);

	if (!stream->open(platform::file_to_read(file_name.c_str()).c_str(), std::ios::in | std::ios::binary))
		return;
	m_stream.reset(stream.release());
}

void t_campaign_file_opener::open_resource(std::string const& name)
{
	t_pointer_cache<t_campaign_file> cache;
	t_cached_ptr<t_campaign_file>    file;

	cache = t_pointer_cache<t_campaign_file>(name);
	file = cache.get();
	if (file.get_cache() == NULL)
		return;

	t_counted_ptr<t_memory_buffer_counted> data = file->get_data_buffer();
	t_memory_buffer*                       stream = new t_memory_buffer(data);

	stream->merge_buffers_for_read();
	m_stream.reset(stream);
}

namespace
{
	bool read_signature_and_version(std::streambuf& stream, i32& version)
	{
		char signature[k_signature_length];

		if (::read(stream, signature, sizeof(signature)) != sizeof(signature)
      || memcmp(signature, k_signature, sizeof(signature)) != 0)
			return false;
		version = get<i32>(stream);
		return version >= k_minimum_version && version <= k_current_version;
	}

	template <class t_header>
	t_counted_ptr<t_header> create_and_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_counted_ptr<t_header> header(new t_header);

		if (!header->read(stream, handler))
			return t_counted_ptr<t_header>();
		return header;
	}
}

// Never called.
void t_campaign_file_header_visitor::visit(t_multi_scenario_campaign_file_header& header)
{
	visit(static_cast<t_multi_scenario_campaign_file_header const&>(header));
}

// Never called.
void t_campaign_file_header_visitor::visit(t_multi_scenario_campaign_file_header const&)
{
}

// Never called.
void t_campaign_file_header_visitor::visit(t_single_scenario_campaign_file_header& header)
{
	visit(static_cast<t_single_scenario_campaign_file_header const&>(header));
}

// Never called.
void t_campaign_file_header_visitor::visit(t_single_scenario_campaign_file_header const&)
{
}

t_single_scenario_campaign_file_header::t_single_scenario_campaign_file_header()
	: m_map_header(new t_map_header), m_map_data_start(0), m_map_data_end(0)
{
}

t_single_scenario_campaign_file_header::~t_single_scenario_campaign_file_header()
{
}

void t_single_scenario_campaign_file_header::accept(t_campaign_file_header_visitor& visitor)
{
	visitor.visit(*this);
}

void t_single_scenario_campaign_file_header::accept(t_campaign_file_header_visitor& visitor) const
{
	visitor.visit(*this);
}

t_counted_ptr<t_carryover_data> t_single_scenario_campaign_file_header::create_carryover_data() const
{
	return NULL;
}

i32 t_single_scenario_campaign_file_header::get_map_count() const
{
	return 1;
}

std::streampos t_single_scenario_campaign_file_header::get_map_data_end(i32 map_num) const
{
	assert(map_num == 0);
	return m_map_data_end;
}

std::streampos t_single_scenario_campaign_file_header::get_map_data_start(i32 map_num) const
{
	assert(map_num == 0);
	return m_map_data_start;
}

t_map_header const& t_single_scenario_campaign_file_header::get_map_header(i32 map_num) const
{
	assert(map_num == 0);
	return *m_map_header;
}

std::string const& t_single_scenario_campaign_file_header::get_name() const
{
	return m_map_header->name;
}

bool t_single_scenario_campaign_file_header::has_been_completed() const
{
	return false;
}

bool t_single_scenario_campaign_file_header::has_required_campaigns(t_string_vector& missing) const
{
	missing.clear();
	return true;
}

bool t_single_scenario_campaign_file_header::is_multi_scenario() const
{
	return false;
}

bool t_single_scenario_campaign_file_header::read(std::streambuf& stream, t_progress_handler* handler)
{
	m_map_data_start = stream.pubseekoff(0, std::ios::cur);
	m_map_data_end = stream.pubseekoff(0, std::ios::end);
	stream.pubseekpos(m_map_data_start);
	try
	{
		t_inflate_filter filter(stream);

		if (!::read(filter, *m_map_header, handler))
			return false;
	}
	catch (t_inflate_filter::t_data_error const&)
	{
		return false;
	}
	return true;
}

bool t_single_scenario_campaign_file_header::can_choose_position() const
{
	if (m_map_header.get() == NULL)
		return false;

	i32 human_count = 0;

	for (i32 i = 0; i < k_max_players; i++)
	{
		if (m_map_header->can_be_human[i])
			human_count++;
		if (human_count > 1)
			return true;
	}
	return false;
}

// Never called.
void t_single_scenario_campaign_file_header::set_map_header(t_map_header const& header)
{
	*m_map_header = header;
}

t_multi_scenario_campaign_file_header::t_multi_scenario_campaign_file_header()
{
	m_can_carry_out = false;
	m_has_carry_in = false;
}

t_multi_scenario_campaign_file_header::~t_multi_scenario_campaign_file_header()
{
}

void t_multi_scenario_campaign_file_header::accept(t_campaign_file_header_visitor& visitor)
{
	visitor.visit(*this);
}

void t_multi_scenario_campaign_file_header::accept(t_campaign_file_header_visitor& visitor) const
{
	visitor.visit(*this);
}

i32 t_multi_scenario_campaign_file_header::get_map_count() const
{
	return m_map_info.size();
}

std::streampos t_multi_scenario_campaign_file_header::get_map_data_end(i32 map_num) const
{
	assert(map_num >= 0 && map_num < m_map_info.size());
	return m_map_info[map_num].end;
}

std::streampos t_multi_scenario_campaign_file_header::get_map_data_start(i32 map_num) const
{
	assert(map_num >= 0 && map_num < m_map_info.size());
	return m_map_info[map_num].start;
}

t_map_header const& t_multi_scenario_campaign_file_header::get_map_header(i32 map_num) const
{
	assert(map_num >= 0 && map_num < m_map_info.size());
	return *m_map_info[map_num].header;
}

std::string const& t_multi_scenario_campaign_file_header::get_name() const
{
	return m_name;
}

std::string const& t_multi_scenario_campaign_file_header::get_description() const
{
	return m_description;
}

bool t_multi_scenario_campaign_file_header::is_multi_scenario() const
{
	return true;
}

bool t_multi_scenario_campaign_file_header::has_been_completed() const
{
	t_resource_directory directory;

	if (!add_resource_file(k_carryover_file_name, directory))
		return false;

	t_pointer_cache<t_cross_campaign_carryover> cache(k_internal_prefix + m_name, directory);

	return cache.get() != NULL;
}

// Reads the head of a campaign file. Version 1 brings the description, version 2 the campaigns
// whose heroes and artifacts it takes and whether others may take its own, and version 3 the
// choice of the position. Each map is compressed for itself, so the game notes where each one
// lies and reads only its header. Name, description and maps change only if all of it could
// be read; the fields of versions 2 and 3 change at once.
bool t_multi_scenario_campaign_file_header::read(std::streambuf& stream, t_progress_handler* handler)
{
	i32 const k_version = k_campaign_version_with_position_choice;
	i32       version = get<u16>(stream);

	if (version < 0 || version > k_version)
		return false;

	std::string name;
	std::string description;

	if (!read_string16(stream, name) || (version >= k_campaign_version_with_description && !read_string16(stream, description)))
		return false;
	if (version < k_campaign_version_with_carryover)
	{
		m_can_carry_out = false;
		m_has_carry_in = false;
		m_carry_in_campaigns.clear();
	}
	else
	{
		m_has_carry_in = get<bool>(stream);
		if (m_has_carry_in)
		{
			if (!::read(stream, m_carry_in_campaigns))
				return false;
		}
		else
			m_carry_in_campaigns.clear();
		m_can_carry_out = get<bool>(stream);
	}
	if (version < k_campaign_version_with_position_choice)
		m_position_choice.clear();
	else if (!m_position_choice.read(stream))
		return false;

	i32 map_count = get<u16>(stream);

	if (map_count <= 0)
		return false;

	std::vector<i32>       map_lengths(map_count);
	std::vector<t_map_info> map_info(map_count);
	i32                     i;

	for (i = 0; i < map_count; i++)
		map_lengths[i] = get<u32>(stream);

	std::streampos start = stream.pubseekoff(0, std::ios::cur);

	i = 0;
	while (true)
	{
		std::streampos end = start + std::streamoff(map_lengths[i]);
		t_map_info&    info = map_info[i];

		info.start = start;
		info.end = end;
		info.header = new t_map_header;
		stream.pubseekpos(start);
		try
		{
			t_inflate_filter filter(stream);

			if (!::read(filter, *info.header, handler))
				return false;
		}
		catch (t_inflate_filter::t_data_error const&)
		{
			return false;
		}
		i++;
		if (i >= map_count)
			break;
		start = end;
	}
	m_name.swap(name);
	m_description.swap(description);
	m_map_info.swap(map_info);
	return true;
}

// Whether all campaigns that this one needs have been won. "missing" gets the others.
bool t_multi_scenario_campaign_file_header::has_required_campaigns(t_string_vector& missing) const
{
	missing.clear();
	if (!m_has_carry_in)
		return true;

	t_resource_directory directory;

	if (!add_resource_file(k_carryover_file_name, directory))
	{
		missing = m_carry_in_campaigns;
		return false;
	}

	std::vector<std::string>::const_iterator name;

	for (name = m_carry_in_campaigns.begin(); name != m_carry_in_campaigns.end(); name++)
	{
		t_pointer_cache<t_cross_campaign_carryover> cache(k_internal_prefix + *name, directory);
		t_cached_ptr<t_cross_campaign_carryover>    data = cache.get();

		if (data == NULL || !data->has_data())
			missing.push_back(*name);
	}
	return missing.empty();
}

// Unset if one of the campaigns that this one needs has not been won.
t_counted_ptr<t_carryover_data> t_multi_scenario_campaign_file_header::create_carryover_data() const
{
	t_counted_ptr<t_carryover_data> result(new t_carryover_data);

	if (!m_has_carry_in)
		return result;

	t_resource_directory directory;

	if (!add_resource_file(k_carryover_file_name, directory))
		return NULL;

	std::vector<std::string>::const_iterator name;

	for (name = m_carry_in_campaigns.begin(); name != m_carry_in_campaigns.end(); name++)
	{
		t_pointer_cache<t_cross_campaign_carryover> cache(k_internal_prefix + *name, directory);
		t_cached_ptr<t_cross_campaign_carryover>    file = cache.get();

		if (file.get_cache() == NULL)
			return NULL;
		if (!file->has_data())
			return NULL;

		t_counted_ptr<t_memory_buffer_counted> data = file->get_data_buffer();

		data->merge_buffers_for_read();
		if (!result->append(*data))
			return NULL;
	}
	return result;
}

// Writes what this campaign leaves for others into the archive data/carryover.dat, in the place of
// an older entry, without asking. The entry of a campaign that leaves nothing says only that it has
// been won.
void t_multi_scenario_campaign_file_header::save_carryover_data(t_counted_ptr<t_carryover_data> data) const
{
	t_keyword_replacer replacer;

	replacer.add_keyword("%filename", k_carryover_file_name);
	try
	{
		create_empty_file(k_carryover_file_name);

		std::filebuf file;

		do
		{
			try
			{
				std::ios_base::openmode mode = std::ios_base::in | std::ios_base::out | std::ios_base::binary;

				file.open(platform::file_to_update(k_carryover_file_name).c_str(), mode);
			}
			catch (...)
			{
			}
			if (!file.is_open())
			{
				if (!yes_no_dialog(replacer(k_text_retry_carryout_save), true))
					return;
			}
		} while (!file.is_open());

		std::string           name = std::string(t_resource_traits<t_cross_campaign_carryover>::prefix) + "." + k_internal_prefix
		                   + m_name + ".h4d";
		t_resource_file_dir   directory;
		t_resource_dir_entry  new_entry;
		t_resource_dir_entry* entry;
		char                  bytes[2];
		i32                   count = file.sgetn(bytes, 1);
		bool                  is_empty = count == 0;

		if (!is_empty && !directory.read(file))
			throw t_streambuf_read_failure();
		file.pubseekoff(0, std::ios_base::beg);

		i32 i;

		for (i = 0; i < directory.get_size(); i++)
		{
			entry = &directory[i];
			if (string_insensitive_compare(name, entry->m_name) == 0)
				break;
		}
		if (i == directory.get_size())
		{
			entry = &new_entry;
			entry->m_name = name;
			entry->m_date = time(NULL);
			entry->m_compression = k_carryover_compression;
			directory.add(*entry);
		}
		else
		{
			entry->m_date = time(NULL);
			directory.update(*entry);
		}

		t_memory_buffer buffer;

		{
			t_deflate_filter           filter(buffer, k_carryover_compression);
			t_cross_campaign_carryover carryover(m_can_carry_out);

			if (m_can_carry_out)
			{
				t_counted_ptr<t_memory_buffer_counted> data_buffer = carryover.get_data_buffer();

				if (!data->write_without_scores(*data_buffer))
					throw t_streambuf_read_failure();
			}
			if (!carryover.write(filter))
				throw t_streambuf_read_failure();
		}

		std::string contents(buffer.copy_buffer());

		if (!directory.write(file, *entry, contents))
			throw t_streambuf_read_failure();
		if (!directory.write(file))
			throw t_streambuf_read_failure();
	}
	catch (...)
	{
		ok_dialog(replacer(k_text_carryout_data_save_failed));
	}
}

bool t_multi_scenario_campaign_file_header::can_choose_position() const
{
	return m_position_choice.is_enabled();
}

// A file with a single map or a campaign, in its newest version, with the bytes of each part:
//
//     10             4         1
//     +--------------+---------+-------------+-----
//     | "H4CAMPAIGN" | version | is campaign | the map, or this:
//     +--------------+---------+-------------+-----
//
//     2         string   string        1, names   1           3 or more
//     +---------+------+-------------+----------+-----------+-----------------+
//     | version | name | description | carry in | carry out | position choice |  ...
//     +---------+------+-------------+----------+-----------+-----------------+
//
//          2      4 a map
//          +------+---------+-------+-------+-----
//     ...  | maps | lengths | map 1 | map 2 | ...
//          +------+---------+-------+-------+-----
//
// Each map is compressed for itself. The names behind "carry in" are there only if it is 1: those
// of the campaigns that this one goes on from.
t_counted_ptr<t_campaign_file_header> create_campaign_file_header(t_campaign_file_ref const& ref,
                                                                  t_progress_handler*        handler)
{
	t_owned_ptr<std::streambuf> stream(open_campaign_file(ref));

	if (stream.get() == NULL)
		return t_counted_ptr<t_campaign_file_header>();

	i32 version;

	if (!read_signature_and_version(*stream, version))
		return t_counted_ptr<t_campaign_file_header>();

	bool is_multi_scenario = get<u8>(*stream) != 0;

	if (is_multi_scenario)
		return create_and_read<t_multi_scenario_campaign_file_header>(*stream, handler);
	return create_and_read<t_single_scenario_campaign_file_header>(*stream, handler);
}

t_counted_ptr<t_single_scenario_campaign_file_header>
create_single_scenario_campaign_file_header(t_campaign_file_ref const& ref, t_progress_handler* handler)
{
	t_owned_ptr<std::streambuf> stream(open_campaign_file(ref));

	if (stream.get() == NULL)
		return t_counted_ptr<t_single_scenario_campaign_file_header>();

	i32 version;

	if (!read_signature_and_version(*stream, version))
		return t_counted_ptr<t_single_scenario_campaign_file_header>();

	bool is_multi_scenario = get<u8>(*stream) != 0;

	if (is_multi_scenario)
		return t_counted_ptr<t_single_scenario_campaign_file_header>();
	return create_and_read<t_single_scenario_campaign_file_header>(*stream, handler);
}

t_counted_ptr<t_multi_scenario_campaign_file_header>
create_multi_scenario_campaign_file_header(t_campaign_file_ref const& ref, t_progress_handler* handler)
{
	t_owned_ptr<std::streambuf> stream(open_campaign_file(ref));

	if (stream.get() == NULL)
		return t_counted_ptr<t_multi_scenario_campaign_file_header>();

	i32 version;

	if (!read_signature_and_version(*stream, version))
		return t_counted_ptr<t_multi_scenario_campaign_file_header>();

	bool is_multi_scenario = get<u8>(*stream) != 0;

	if (!is_multi_scenario)
		return t_counted_ptr<t_multi_scenario_campaign_file_header>();
	return create_and_read<t_multi_scenario_campaign_file_header>(*stream, handler);
}

std::unique_ptr<std::streambuf> open_campaign_file(t_campaign_file_ref const& ref)
{
	return t_campaign_file_opener()(ref);
}
