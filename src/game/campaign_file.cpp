#include "precompiled.h"

// Evidence: in the debug build <iostream> is read in front of the header of the class.
#include <fstream>
#include <iostream>

#include "campaign_file.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0097e530)
char const t_resource_traits<t_campaign_file>::prefix[] = "game_maps";
DATA(0x0097e53c)
char const t_resource_traits<t_campaign_file>::extension[] = "h4c";

namespace
{
	DATA(0x00a5c58c)
	unsigned short k_campaign_file_version = 1;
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
	int version = get<long>(stream); // nobody looks at the version

	m_data_buffer->read(stream);
	return true;
}

// Dead in retail (never called).
bool t_campaign_file::write(std::streambuf& stream) const
{
	char version = k_campaign_file_version;

	put<int>(stream, version);
	m_data_buffer->write(stream);
	return true;
}

VA(0x005a8610, 0x1d)
t_counted_ptr<t_memory_buffer_counted> t_campaign_file::get_data_buffer()
{
	return m_data_buffer;
}

// Dead in retail (never called).
void t_campaign_file::load_campaign_file(std::string& name)
{
	if (name.empty() == true)
		return;

	std::filebuf file;

	if (file.open(name.c_str(), std::ios_base::in | std::ios_base::binary) == 0)
		return;
	load_campaign_file(file);
	file.close();
}

// Dead in retail (never called).
void t_campaign_file::load_campaign_file(std::streambuf& stream)
{
	m_data_buffer->clear_buffer();

	int  size = 4096;
	int  count = 0;
	char buffer[4097] = "";

	m_data_buffer->resize_working_buffer(size);
	while (true)
	{
		count = stream.sgetn(buffer, size);
		m_data_buffer->sputn(buffer, count);
		if (count < size)
			break;
	}
	m_data_buffer->pubsync();
	m_data_buffer->reset_for_read();
}

// Dead in retail (never called).
void t_campaign_file::save_campaign_file(std::streambuf& stream) const
{
	m_data_buffer->dump_memory(stream);
}
