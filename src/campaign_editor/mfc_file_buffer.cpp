#include "stdafx.h"

#include "mfc_file_buffer.h"

VA(0x005fa970, 0xcd)
t_mfc_file_buffer::t_mfc_file_buffer(CFile& file)
	: m_file(file), m_buffer(new char[k_buffer_size])
{
	setg(m_buffer.get(), m_buffer.get() + k_buffer_size, m_buffer.get() + k_buffer_size);
	setp(m_buffer.get(), m_buffer.get() + k_buffer_size);
}

VA(0x005faa60, 0xdf)
t_mfc_file_buffer::~t_mfc_file_buffer()
{
	try
	{
		sync();
		if (gptr() < egptr())
			m_file.Seek(gptr() - egptr(), CFile::current);
	}
	catch (CException* exception)
	{
		exception->Delete();
	}
	catch (...)
	{
	}
}

VA(0x005fab40, 0x18c)
std::streambuf::pos_type t_mfc_file_buffer::seekoff(off_type offset, std::ios_base::seekdir direction,
                                                    std::ios_base::openmode which)
{
	if (sync() == -1)
		return pos_type(std::_BADOFF);
	if (gptr() < egptr())
	{
		if (direction == std::ios_base::cur)
			offset += gptr() - egptr();
		setg(m_buffer.get(), m_buffer.get() + k_buffer_size, m_buffer.get() + k_buffer_size);
	}

	CFile::SeekPosition origin;

	switch (direction)
	{
		case std::ios_base::beg:
			origin = CFile::begin;
			break;
		case std::ios_base::cur:
			origin = CFile::current;
			break;
		case std::ios_base::end:
			origin = CFile::end;
			break;
	}
	try
	{
		offset = m_file.Seek(offset, origin);
	}
	catch (CFileException* exception)
	{
		exception->Delete();
		return pos_type(std::_BADOFF);
	}
	return pos_type(offset);
}

VA(0x005facd0, 0x23)
std::streambuf::pos_type t_mfc_file_buffer::seekpos(pos_type position, std::ios_base::openmode which)
{
	return seekoff(off_type(position), std::ios_base::beg, which);
}

VA(0x005fad00, 0xa4)
int t_mfc_file_buffer::sync()
{
	if (pptr() > pbase())
	{
		try
		{
			m_file.Write(pbase(), pptr() - pbase());
			m_file.Flush();
			setp(m_buffer.get(), m_buffer.get() + k_buffer_size);
		}
		catch (CFileException* exception)
		{
			exception->Delete();
			return -1;
		}
	}
	return 0;
}

VA(0x005fadb0, 0x9b)
std::streambuf::int_type t_mfc_file_buffer::underflow()
{
	try
	{
		UINT count = m_file.Read(eback(), k_buffer_size);

		setg(m_buffer.get(), m_buffer.get(), m_buffer.get() + count);
		if (egptr() > eback())
			return traits_type::to_int_type(*gptr());
	}
	catch (CFileException* exception)
	{
		exception->Delete();
	}
	return traits_type::eof();
}

VA(0x005fae50, 0xd6)
std::streambuf::int_type t_mfc_file_buffer::overflow(int_type character)
{
	if (character != traits_type::eof())
	{
		if (pptr() > pbase())
		{
			try
			{
				m_file.Write(pbase(), pptr() - pbase());
				setp(m_buffer.get(), m_buffer.get() + k_buffer_size);
			}
			catch (CFileException* exception)
			{
				exception->Delete();
				return traits_type::eof();
			}
		}
		*pptr() = character;
		pbump(1);
		return character;
	}
	return traits_type::not_eof(character);
}
