#include "precompiled.h"

#include "campaign_file.h"

#include <fstream>
#include <iostream>

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0097e530)
char const t_resource_traits<t_campaign_file>::prefix[] = "game_maps";
DATA(0x0097e53c)
char const t_resource_traits<t_campaign_file>::extension[] = "h4c";

namespace
{
	int const k_current_version = 1;
}

VA(0x005a84f0, 0x6d)
t_campaign_file::t_campaign_file()
	: m_data_buffer(new t_memory_buffer_counted(1))
{
}

VA(0x005a8580, 0x1d)
t_campaign_file::~t_campaign_file()
{
}

VA(0x005a85a0, 0x62)
bool t_campaign_file::read(std::streambuf& stream)
{
	int version = get<int>(stream);

	m_data_buffer->read(stream);
	return true;
}

// Dead in retail (never called):
bool t_campaign_file::write(std::streambuf& stream) const
{
	int version = k_current_version;

	put<int>(stream, version);
	m_data_buffer->write(stream);
	return true;
}

VA(0x005a8610, 0x1d)
t_counted_ptr<t_memory_buffer_counted> t_campaign_file::get_data_buffer()
{
	return m_data_buffer;
}

// Dead in retail (never called):
void t_campaign_file::save_campaign_file(std::streambuf& stream) const
{
	m_data_buffer->dump_memory(stream);
}

// The debug build of 2002 has two functions more, void load_campaign_file(std::string&) and
// void load_campaign_file(std::streambuf&), which the game never calls.
//
// Evidence: one of them uses a std::filebuf, because the initializer of the unit's template statics (0x005a8630) also
// constructs std::codecvt<char, char, int>::id. Their statements are unknown.
