#include "precompiled.h"

#include "cross_campaign_carryover.h"

#include "compression.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "platform/file.h"

#include <fstream>
#include <iostream>

char const t_resource_traits<t_cross_campaign_carryover>::prefix[] = "cross_campaign_carryover";
char const t_resource_traits<t_cross_campaign_carryover>::extension[] = "ccc";

i32 const k_carryover_compression = k_default_compression;

static u16 g_version = 1;

t_cross_campaign_carryover::t_cross_campaign_carryover(bool has_data)
	: m_data_buffer(new t_memory_buffer_counted(4096)), m_has_data(has_data)
{
}

t_cross_campaign_carryover::~t_cross_campaign_carryover()
{
}

bool t_cross_campaign_carryover::read(std::streambuf& stream)
{
	u16 version = get<u16>(stream);

	if (version > g_version)
		return false;
	if (version < 1)
		m_has_data = true;
	else
		m_has_data = get<bool>(stream);
	if (m_has_data && !m_data_buffer->read(stream))
		return false;
	return true;
}

bool t_cross_campaign_carryover::write(std::streambuf& stream) const
{
	put(stream, g_version);
	put(stream, m_has_data);
	m_data_buffer->compact();
	if (m_has_data)
		m_data_buffer->write(stream);
	return true;
}

t_counted_ptr<t_memory_buffer_counted> t_cross_campaign_carryover::get_data_buffer()
{
	return m_data_buffer;
}

// Never called: the twin of t_campaign_file::load_campaign_file.
void t_cross_campaign_carryover::load_carryover_file(std::string& name)
{
	if (name.empty() == true)
		return;

	std::filebuf file;

	if (file.open(platform::file_to_read(name.c_str()).c_str(), std::ios_base::in | std::ios_base::binary) == NULL)
		return;
	read(file);
	file.close();
}
