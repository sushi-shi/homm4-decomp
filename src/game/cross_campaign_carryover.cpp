#include "precompiled.h"

#include "cross_campaign_carryover.h"

#include "compression.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

#include "va.h"

#include <iostream>

DATA(0x009857c0)
char const t_resource_traits<t_cross_campaign_carryover>::prefix[] = "cross_campaign_carryover";
DATA(0x009857dc)
char const t_resource_traits<t_cross_campaign_carryover>::extension[] = "ccc";

DATA(0x009857e0)
long const k_carryover_compression = k_default_compression;

DATA(0x00a65034)
static unsigned short g_version = 1;

VA(0x00658610, 0x79)
t_cross_campaign_carryover::t_cross_campaign_carryover(bool has_data)
	: m_data_buffer(new t_memory_buffer_counted(4096)), m_has_data(has_data)
{
}

VA(0x006586b0, 0x1d)
t_cross_campaign_carryover::~t_cross_campaign_carryover()
{
}

VA(0x006586d0, 0xbd)
bool t_cross_campaign_carryover::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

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

VA(0x00658790, 0xaa)
bool t_cross_campaign_carryover::write(std::streambuf& stream) const
{
	put(stream, g_version);
	put(stream, m_has_data);
	m_data_buffer->compact();
	if (m_has_data)
		m_data_buffer->write(stream);
	return true;
}

// Evidence: folded with t_campaign_file::get_data_buffer, an ordinary function, so this one is no inline function.
t_counted_ptr<t_memory_buffer_counted> t_cross_campaign_carryover::get_data_buffer()
{
	return m_data_buffer;
}
