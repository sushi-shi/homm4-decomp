#include "precompiled.h"

#include "high_scores.h"

#include <assert.h>
#include <fstream>
#include <iostream>
#include <stdlib.h>

#include "adventure_map.h"
#include "compressed_filter.h"
#include "elements_of.h"
#include "external_string.h"
#include "format_string.h"
#include "keyword_replacer.h"
#include "replace_keywords.h"
#include "score_computer.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "windows_game.h"

namespace
{

	DATA_AT(0x00abdc10)
	std::string const k_high_scores_file_name("data\\high_scores.dat");

	DATA_AT(0x00abdbf8)
	t_external_string const k_player_name_1("player_name_1.high_score");
	DATA_AT(0x00abdbe0)
	t_external_string const k_player_name_2("player_name_2.high_score");
	DATA_AT(0x00abdbc8)
	t_external_string const k_player_name_3("player_name_3.high_score");
	DATA_AT(0x00abdbb0)
	t_external_string const k_player_name_4("player_name_4.high_score");
	DATA_AT(0x00abdb98)
	t_external_string const k_player_name_5("player_name_5.high_score");
	DATA_AT(0x00abdb80)
	t_external_string const k_player_name_6("player_name_6.high_score");
	DATA_AT(0x00abdb68)
	t_external_string const k_player_name_7("player_name_7.high_score");
	DATA_AT(0x00abdb50)
	t_external_string const k_player_name_8("player_name_8.high_score");
	DATA_AT(0x00abdb38)
	t_external_string const k_player_name_9("player_name_9.high_score");
	DATA_AT(0x00abdb20)
	t_external_string const k_player_name_10("player_name_10.high_score");
	DATA_AT(0x00abdb08)
	t_external_string const k_player_name_campaign_1("player_name_campaign_1.high_score");
	DATA_AT(0x00abdaf0)
	t_external_string const k_player_name_campaign_2("player_name_campaign_2.high_score");
	DATA_AT(0x00abdad8)
	t_external_string const k_player_name_campaign_3("player_name_campaign_3.high_score");
	DATA_AT(0x00abdac0)
	t_external_string const k_player_name_campaign_4("player_name_campaign_4.high_score");
	DATA_AT(0x00abdaa8)
	t_external_string const k_player_name_campaign_5("player_name_campaign_5.high_score");
	DATA_AT(0x00abda90)
	t_external_string const k_player_name_campaign_6("player_name_campaign_6.high_score");
	DATA_AT(0x00abda78)
	t_external_string const k_player_name_campaign_7("player_name_campaign_7.high_score");
	DATA_AT(0x00abda60)
	t_external_string const k_player_name_campaign_8("player_name_campaign_8.high_score");
	DATA_AT(0x00abda48)
	t_external_string const k_player_name_campaign_9("player_name_campaign_9.high_score");
	DATA_AT(0x00abda30)
	t_external_string const k_player_name_campaign_10("player_name_campaign_10.high_score");
	DATA_AT(0x00abda18)
	t_external_string const k_map_name_1("map_name_1.high_score");
	DATA_AT(0x00abda00)
	t_external_string const k_map_name_2("map_name_2.high_score");
	DATA_AT(0x00abd9e8)
	t_external_string const k_map_name_3("map_name_3.high_score");
	DATA_AT(0x00abd9d0)
	t_external_string const k_map_name_4("map_name_4.high_score");
	DATA_AT(0x00abd9b8)
	t_external_string const k_map_name_5("map_name_5.high_score");
	DATA_AT(0x00abd9a0)
	t_external_string const k_map_name_6("map_name_6.high_score");
	DATA_AT(0x00abd988)
	t_external_string const k_map_name_7("map_name_7.high_score");
	DATA_AT(0x00abd970)
	t_external_string const k_map_name_8("map_name_8.high_score");
	DATA_AT(0x00abd958)
	t_external_string const k_map_name_9("map_name_9.high_score");
	DATA_AT(0x00abd940)
	t_external_string const k_map_name_10("map_name_10.high_score");
	DATA_AT(0x00abd928)
	t_external_string const k_campaign_name_1("campaign_name_1.high_score");
	DATA_AT(0x00abd910)
	t_external_string const k_campaign_name_2("campaign_name_2.high_score");
	DATA_AT(0x00abd8f8)
	t_external_string const k_campaign_name_3("campaign_name_3.high_score");
	DATA_AT(0x00abd8e0)
	t_external_string const k_campaign_name_4("campaign_name_4.high_score");
	DATA_AT(0x00abd8c8)
	t_external_string const k_campaign_name_5("campaign_name_5.high_score");
	DATA_AT(0x00abd8b0)
	t_external_string const k_campaign_name_6("campaign_name_6.high_score");
	DATA_AT(0x00abd898)
	t_external_string const k_campaign_name_7("campaign_name_7.high_score");
	DATA_AT(0x00abd880)
	t_external_string const k_campaign_name_8("campaign_name_8.high_score");
	DATA_AT(0x00abd868)
	t_external_string const k_campaign_name_9("campaign_name_9.high_score");
	DATA_AT(0x00abd850)
	t_external_string const k_campaign_name_10("campaign_name_10.high_score");

	DATA_AT(0x00a6f810)
	int k_initial_days[] = { 15, 22, 21, 37, 41, 29, 51, 44, 38, 55 };
	DATA_AT(0x00a6f838)
	int k_initial_score[] = { 294, 278, 249, 228, 215, 186, 177, 156, 130, 118 };
	DATA_AT(0x00a6f860)
	int k_initial_camp_days[] = { 23, 27, 29, 31, 51, 28, 31, 52, 12, 57 };
	DATA_AT(0x00a6f888)
	int k_initial_camp_score[] = { 1455, 1380, 1265, 1185, 1070, 975, 845, 765, 685, 555 };

	VA(0x007413e0, 0x19f)
	std::string const get_file_name()
	{
		std::string result = get_current_folder();

		if (result[result.length() - 1] != '\\')
			result += '\\';
		result += k_high_scores_file_name;
		return result;
	}

	VA(0x00741580, 0x1e6)
	bool read_score_entry(std::streambuf& stream, t_high_score_entry* entry)
	{
		t_high_score_entry* result = entry; // Dead in retail (never read): the debug build has it

		entry->set_portrait_type(get<t_creature_type>(stream));

		std::string text;

		if (read_string16(stream, text))
			entry->set_days(text);
		else
			return false;
		if (read_string16(stream, text))
			entry->set_score(text);
		else
			return false;
		if (read_string16(stream, text))
			entry->set_player_name(text);
		else
			return false;
		if (read_string16(stream, text))
			entry->set_map_name(text);
		else
			return false;
		return true;
	}

	VA(0x00741770, 0x181)
	bool write_score_entry(std::streambuf& stream, t_high_score_entry const* entry)
	{
		put(stream, entry->get_portrait_type());
		if (!write_string16(stream, entry->get_days()))
			return false;
		if (!write_string16(stream, entry->get_score()))
			return false;
		if (!write_string16(stream, entry->get_player_name()))
			return false;
		if (!write_string16(stream, entry->get_map_name()))
			return false;
		return true;
	}
}

VA(0x00741900, 0x86)
t_high_scores::t_high_scores()
{
	build_default_scores_table();
}

// The table before anybody has played: ten entries for single maps, with scores from 294 down
// to 118, and ten for campaigns, from 1455 down to 555. The names of players and maps are texts
// of the game, and the creature of an entry is the rank its score earns, out of 1000 for a map
// and out of 5000 for a campaign.
VA(0x00741b80, 0x1116)
void t_high_scores::build_default_scores_table()
{
	t_creature_type portraits[k_entry_count];
	int             i;

	for (i = k_entry_count - 1; i >= 0; i--)
		portraits[i] = get_rank_creature(k_initial_score[i], k_max_scenario_score);

	std::string days = format_string("%d", k_initial_days[0]);
	std::string score = format_string("%d", k_initial_score[0]);

	set_standard_entry(0, days, k_map_name_1, k_player_name_1, portraits[0], score);
	days = format_string("%d", k_initial_days[1]);
	score = format_string("%d", k_initial_score[1]);
	set_standard_entry(1, days, k_map_name_2, k_player_name_2, portraits[1], score);
	days = format_string("%d", k_initial_days[2]);
	score = format_string("%d", k_initial_score[2]);
	set_standard_entry(2, days, k_map_name_3, k_player_name_3, portraits[2], score);
	days = format_string("%d", k_initial_days[3]);
	score = format_string("%d", k_initial_score[3]);
	set_standard_entry(3, days, k_map_name_4, k_player_name_4, portraits[3], score);
	days = format_string("%d", k_initial_days[4]);
	score = format_string("%d", k_initial_score[4]);
	set_standard_entry(4, days, k_map_name_5, k_player_name_5, portraits[4], score);
	days = format_string("%d", k_initial_days[5]);
	score = format_string("%d", k_initial_score[5]);
	set_standard_entry(5, days, k_map_name_6, k_player_name_6, portraits[5], score);
	days = format_string("%d", k_initial_days[6]);
	score = format_string("%d", k_initial_score[6]);
	set_standard_entry(6, days, k_map_name_7, k_player_name_7, portraits[6], score);
	days = format_string("%d", k_initial_days[7]);
	score = format_string("%d", k_initial_score[7]);
	set_standard_entry(7, days, k_map_name_8, k_player_name_8, portraits[7], score);
	days = format_string("%d", k_initial_days[8]);
	score = format_string("%d", k_initial_score[8]);
	set_standard_entry(8, days, k_map_name_9, k_player_name_9, portraits[8], score);
	days = format_string("%d", k_initial_days[9]);
	score = format_string("%d", k_initial_score[9]);
	set_standard_entry(9, days, k_map_name_10, k_player_name_10, portraits[9], score);

	for (i = k_entry_count - 1; i >= 0; i--)
		portraits[i] = get_rank_creature(k_initial_camp_score[i], k_max_campaign_score);

	days = format_string("%d", k_initial_camp_days[0]);
	score = format_string("%d", k_initial_camp_score[0]);
	set_campaign_entry(0, days, k_campaign_name_1, k_player_name_campaign_1, portraits[0], score);
	days = format_string("%d", k_initial_camp_days[1]);
	score = format_string("%d", k_initial_camp_score[1]);
	set_campaign_entry(1, days, k_campaign_name_2, k_player_name_campaign_2, portraits[1], score);
	days = format_string("%d", k_initial_camp_days[2]);
	score = format_string("%d", k_initial_camp_score[2]);
	set_campaign_entry(2, days, k_campaign_name_3, k_player_name_campaign_3, portraits[2], score);
	days = format_string("%d", k_initial_camp_days[3]);
	score = format_string("%d", k_initial_camp_score[3]);
	set_campaign_entry(3, days, k_campaign_name_4, k_player_name_campaign_4, portraits[3], score);
	days = format_string("%d", k_initial_camp_days[4]);
	score = format_string("%d", k_initial_camp_score[4]);
	set_campaign_entry(4, days, k_campaign_name_5, k_player_name_campaign_5, portraits[4], score);
	days = format_string("%d", k_initial_camp_days[5]);
	score = format_string("%d", k_initial_camp_score[5]);
	set_campaign_entry(5, days, k_campaign_name_6, k_player_name_campaign_6, portraits[5], score);
	days = format_string("%d", k_initial_camp_days[6]);
	score = format_string("%d", k_initial_camp_score[6]);
	set_campaign_entry(6, days, k_campaign_name_7, k_player_name_campaign_7, portraits[6], score);
	days = format_string("%d", k_initial_camp_days[7]);
	score = format_string("%d", k_initial_camp_score[7]);
	set_campaign_entry(7, days, k_campaign_name_8, k_player_name_campaign_8, portraits[7], score);
	days = format_string("%d", k_initial_camp_days[8]);
	score = format_string("%d", k_initial_camp_score[8]);
	set_campaign_entry(8, days, k_campaign_name_9, k_player_name_campaign_9, portraits[8], score);
	days = format_string("%d", k_initial_camp_days[9]);
	score = format_string("%d", k_initial_camp_score[9]);
	set_campaign_entry(9, days, k_campaign_name_10, k_player_name_campaign_10, portraits[9], score);
}

// Version 0, then the ten entries of the single maps and the ten of the campaigns.
//
// Evidence: heroes4.exe has it only inside read_high_scores_file.
bool t_high_scores::read(std::streambuf& stream)
{
	int            i;
	unsigned short version = get<unsigned short>(stream);

	if (version != 0)
		return false;
	for (i = 0; i < ELEMENTS_OF(m_standard_entries); i++)
	{
		if (!read_score_entry(stream, &m_standard_entries[i]))
			return false;
	}
	for (i = 0; i < ELEMENTS_OF(m_campaign_entries); i++)
	{
		if (!read_score_entry(stream, &m_campaign_entries[i]))
			return false;
	}
	return true;
}

// Dead in retail (never called).
t_high_score_entry::t_high_score_entry(std::string const& days, std::string const& map_name, std::string const& player_name,
                                       t_creature_type portrait_type, std::string const& score)
	: m_days(days), m_map_name(map_name), m_player_name(player_name), m_portrait_type(portrait_type), m_score(score),
	  m_highlighted(false)
{
	if (m_portrait_type < k_creature_none || m_portrait_type >= k_creature_count)
	{
		assert(false);
		m_portrait_type = k_creature_none;
	}
}

std::string const& t_high_score_entry::get_days() const
{
	return m_days;
}

std::string const& t_high_score_entry::get_map_name() const
{
	return m_map_name;
}

std::string const& t_high_score_entry::get_player_name() const
{
	return m_player_name;
}

t_creature_type t_high_score_entry::get_portrait_type() const
{
	assert(m_portrait_type >= k_creature_none && m_portrait_type < k_creature_count);
	return m_portrait_type;
}

VA(0x00742ca0, 0x4)
std::string const& t_high_score_entry::get_score() const
{
	return m_score;
}

VA(0x00742cb0, 0x232)
void t_high_score_entry::set(std::string const& days, std::string const& map_name, std::string const& player_name,
                             t_creature_type portrait_type, std::string const& score)
{
	m_days = days;
	m_map_name = map_name;
	m_player_name = player_name;
	set_portrait_type(portrait_type);
	m_score = score;
}

void t_high_score_entry::set_days(std::string const& days)
{
	m_days = days;
}

void t_high_score_entry::set_map_name(std::string const& map_name)
{
	m_map_name = map_name;
}

VA(0x00742ef0, 0x131)
void t_high_score_entry::set_player_name(std::string const& player_name)
{
	m_player_name = player_name;
}

VA(0x00743030, 0x17)
void t_high_score_entry::set_portrait_type(t_creature_type portrait_type)
{
	if (portrait_type < k_creature_none || portrait_type >= k_creature_count)
	{
		assert(false);
		portrait_type = k_creature_none;
	}
	m_portrait_type = portrait_type;
}

void t_high_score_entry::set_score(std::string const& score)
{
	m_score = score;
}

VA(0x00743050, 0x26)
t_high_score_entry const* t_high_scores::get_campaign_entry(int index)
{
	if (index >= 0 && index < ELEMENTS_OF(m_campaign_entries))
		return &m_campaign_entries[index];
	return &m_campaign_entries[0];
}

VA(0x00743080, 0x20)
t_high_score_entry const* t_high_scores::get_standard_entry(int index)
{
	if (index >= 0 && index < ELEMENTS_OF(m_standard_entries))
		return &m_standard_entries[index];
	return &m_standard_entries[0];
}

void t_high_scores::set_campaign_entry(int index, std::string const& days, std::string const& map_name,
                                       std::string const& player_name, t_creature_type portrait_type,
                                       std::string const& score)
{
	assert(index < k_entry_count);
	m_campaign_entries[index].set(days, map_name, player_name, portrait_type, score);
}

void t_high_scores::set_standard_entry(int index, std::string const& days, std::string const& map_name,
                                       std::string const& player_name, t_creature_type portrait_type,
                                       std::string const& score)
{
	assert(index < k_entry_count);
	m_standard_entries[index].set(days, map_name, player_name, portrait_type, score);
}

// Evidence: heroes4.exe has it only inside write_high_scores_file.
bool t_high_scores::write(std::streambuf& stream) const
{
	int i;

	put<unsigned short>(stream, 0);
	for (i = 0; i < ELEMENTS_OF(m_standard_entries); i++)
	{
		if (!write_score_entry(stream, &m_standard_entries[i]))
			return false;
	}
	for (i = 0; i < ELEMENTS_OF(m_campaign_entries); i++)
	{
		if (!write_score_entry(stream, &m_campaign_entries[i]))
			return false;
	}
	return true;
}

// Puts a new result in its place and drops the last one. False if it is not
// better than any of the ten.
VA(0x007430a0, 0x1ee)
bool t_high_scores::check_high_scores(std::string const& map_name, int days, int score, std::string const& player_name,
                                      bool is_standard, t_creature_type portrait_type)
{
	t_high_score_entry* entries = m_standard_entries;
	int                 i;
	int                 j = 0;

	if (!is_standard)
		entries = m_campaign_entries;
	for (i = 0; i < ELEMENTS_OF(m_standard_entries); i++)
	{
		if (score > atoi(entries[i].get_score().c_str()))
		{
			for (j = k_entry_count - 1; j > i; j--)
				entries[j] = entries[j - 1];
			entries[i].set_highlighted(true);
			entries[i].set(format_string("%d", days), map_name, player_name, portrait_type, format_string("%d", score));
			return true;
		}
	}
	return false;
}

// Dead in retail (never used):
DATA_AT(0x00abd838)
static t_external_string const k_text_read_problem("high_score_read_problem.misc");

// Retail bug: an empty or cut file makes get() throw, and nobody catches it: the game ends. A full
// disk leaves such a file behind, see write_high_scores_file().
VA(0x007433a0, 0x2ff)
t_counted_ptr<t_high_scores> read_high_scores_file()
{
	std::filebuf                 file;
	std::string                  message; // Dead in retail (never used)
	bool                         success = false;
	t_counted_ptr<t_high_scores> result = new t_high_scores;

	success = file.open(get_file_name().c_str(), std::ios_base::in | std::ios_base::binary) != NULL;
	if (success)
	{
		t_inflate_filter stream(file);

		success = result->read(stream);
	}
	return result;
}

// Retail bug: the file is emptied first, and the failure on a full disk happens in the destructor
// of the packed stream, which swallows it. So nobody is told.
VA(0x007436a0, 0x39d)
bool write_high_scores_file(t_counted_ptr<t_high_scores> scores)
{
	std::filebuf file;
	std::string  message;
	bool         result;

	if (file.open(get_file_name().c_str(), std::ios_base::out | std::ios_base::binary) == NULL)
	{
		message = replace_keywords(k_text_open_failure, "%file_name", get_file_name());
		ok_dialog(message);
		result = false;
	}
	else
	{
		t_deflate_filter stream(file);

		result = scores->write(stream);
	}
	return result;
}
