#include "precompiled.h"

#include "shared_file.h"

#include <assert.h>
#include <stdio.h>

#include "os_file.h"
#include "standard_c_file.h"
#include "va.h"

static int const k_buffer_size = 0x4000;

// Dead in retail (never called):
t_shared_file::t_shared_file()
{
}

VA(0x008413d0, 0x181)
t_shared_file::t_shared_file(std::string name, std::string mode, t_derived_file_systems file_system)
{
	switch (file_system)
	{
	case k_os_file_system:
		m_file.reset(new t_os_file);
		break;
	default:
		m_file.reset(new t_standard_c_file);
		break;
	}
	m_file->open(name.c_str(), mode.c_str());
	m_name = name;
	m_file_system = file_system;
}

VA(0x00841560, 0xa5)
t_shared_file::~t_shared_file()
{
	if (m_file.get() != 0)
		m_file->close();
}

// Dead in retail (never called), like the other functions of this class:
t_resource_shared_file::t_resource_shared_file()
{
}

t_resource_shared_file::t_resource_shared_file(std::string name, std::string mode, t_derived_file_systems file_system)
	: t_shared_file(name, mode, file_system)
{
}

bool t_resource_shared_file::open(char const* name, char const* mode, t_derived_file_systems file_system)
{
	m_file_system = file_system;
	switch (m_file_system)
	{
	case k_os_file_system:
		m_file.reset(new t_os_file);
		break;
	default:
		m_file.reset(new t_standard_c_file);
		break;
	}

	bool result = m_file->open(name, mode);

	if (result)
		m_name = name;
	return result;
}

bool t_resource_shared_file::close()
{
	bool result = false;

	if (m_file.get() != 0)
		result = m_file->close();
	return result;
}

// Dead in retail (never called).
bool t_resource_shared_file::is_open()
{
	if (m_file.get() == 0)
		return false;
	return m_file->is_open();
}

VA(0x00841610, 0xf3)
t_shared_file_buffer::t_shared_file_buffer(t_shared_file* file)
	: m_buffer(new char[k_buffer_size])
{
	m_shared_file = file;
	m_position = 0;
	setg(m_buffer.get(), m_buffer.get(), m_buffer.get());

	t_data_locker locker(file->get_data_lock());

	m_size = file->get_abstract_file()->filesize();
}

// Retail bug: from the current position the offset is ignored, and any other direction than the
// three leaves the position unset.
VA(0x008417e0, 0x9d)
std::streampos t_shared_file_buffer::seekoff(std::streamoff offset, std::ios_base::seekdir direction,
                                             std::ios_base::openmode mode)
{
	unsigned int length = egptr() - m_buffer.get();
	unsigned int start = m_position - length;
	unsigned int position;

	switch (direction)
	{
	case std::ios_base::beg:
		position = offset;
		break;
	case std::ios_base::cur:
		position = gptr() - m_buffer.get() + start;
		break;
	case std::ios_base::end:
		position = m_size + offset;
		break;
	}
	if (position < 0)
		position = 0;
	else if (position > m_size)
		position = m_size;
	if (position < start || position > m_position)
	{
		setg(m_buffer.get(), m_buffer.get(), m_buffer.get());
		m_position = position;
	}
	else
		setg(m_buffer.get(), m_buffer.get() + (position - start), m_buffer.get() + length);
	return position;
}

VA(0x00841880, 0xd9)
std::streampos t_shared_file_buffer::seekpos(std::streampos position, std::ios_base::openmode mode)
{
	unsigned int length;
	unsigned int start;

	if (position < 0)
		position = 0;
	if (position > m_size)
		position = m_size;
	length = egptr() - m_buffer.get();
	start = m_position - length;
	if (position < start || position > m_position)
	{
		setg(m_buffer.get(), m_buffer.get(), m_buffer.get());
		m_position = position;
	}
	else
		setg(m_buffer.get(), m_buffer.get() + position - start, m_buffer.get() + length);
	return position;
}

VA(0x00841960, 0x96)
int t_shared_file_buffer::underflow()
{
	assert(gptr() >= egptr()); // the debug build has an assertion on both here; the comparison is ours

	unsigned int count = m_size - m_position;

	if (count > k_buffer_size)
		count = k_buffer_size;
	m_shared_file->lock();
	m_shared_file->get_abstract_file()->seek(m_position, SEEK_SET);
	count = m_shared_file->get_abstract_file()->read(m_buffer.get(), 1, count);
	m_shared_file->unlock();
	m_position += count;
	setg(m_buffer.get(), m_buffer.get(), m_buffer.get() + count);

	int result;

	if (egptr() > eback())
		result = traits_type::to_int_type(*gptr());
	else
		result = traits_type::eof();
	return result;
}
