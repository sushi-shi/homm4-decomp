#include "precompiled.h"

#include "cross_campaign_carryover.h"

#include "compression.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

#include "va.h"

#include <fstream>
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

// Evidence: folded with t_campaign_file::get_data_buffer, an ordinary function, so this
// one is no inline function. US 2.2 has it here, behind write, and no copy among the
// functions of t_campaign_file.
t_counted_ptr<t_memory_buffer_counted> t_cross_campaign_carryover::get_data_buffer()
{
	return m_data_buffer;
}

// Dead in retail (never called): the twin of t_campaign_file::load_campaign_file. Its
// name and its body are ours.
//
// Evidence: the initializer 0x00658840 constructs codecvt<char, char, int>::id behind
// ctype<wchar_t>::id. Only a file stream names it, as in the 13 other units with this
// initializer: so a function of this unit used one, and LINK dropped it. The debug build does not
// have the unit, and the Mac's linker drops such functions, too. US 2.2, the first program with
// the class, has the same functions and the same initializer, with no room for another function;
// no editor has the class, and the Mac has no constant of the unit that we lack. So nothing shows
// more of it than the file stream.
void t_cross_campaign_carryover::load_carryover_file(std::string& name)
{
	if (name.empty() == true)
		return;

	std::filebuf file;

	if (file.open(name.c_str(), std::ios_base::in | std::ios_base::binary) == 0)
		return;
	read(file);
	file.close();
}
