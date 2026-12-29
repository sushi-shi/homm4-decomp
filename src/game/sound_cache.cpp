#include "precompiled.h"

#include "abstract_resource_cache.h"
#include "abstract_resource_file.h"
#include "mp3_stream.h"
#include "shared_ptr.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "sound_cache.h"
#include "streambuf_operators.h"
#include "wave_stream.h"

namespace
{
	// Larger sounds stay on the disk while they play.
	int const k_maximum_size_in_memory = 0x19000;

	// Chosen for the match, not proven: the place of this class. The debug build completes the
	// base of it before `t_wave::get_stream`, and any place in front of that function does it.
	class t_sound_cache_data : public t_abstract_resource_cache_data<t_sound>
	{
	public:
		t_sound_cache_data(std::string const& name)
			: t_abstract_resource_cache_data<t_sound>(name)
		{
		}

	protected:
		virtual char const* get_prefix() const;
		virtual t_sound*    do_read(std::streambuf& stream, t_progress_handler* handler);
	}; // SIZE(t_sound_cache_data, 0x48)

	class t_wave_disk_stream : public t_sound_stream
	{
	public:
		t_wave_disk_stream(t_shared_ptr<std::streambuf> stream);

		virtual int read(void* data, unsigned long size);

	protected:
		t_shared_ptr<std::streambuf> m_stream;
	}; // SIZE(t_wave_disk_stream, 0x14)

	VA(0x0085d3a0, 0x79)
	t_wave_disk_stream::t_wave_disk_stream(t_shared_ptr<std::streambuf> stream)
		: m_stream(stream)
	{
	}

	VA(0x0085d4c0, 0x15)
	int t_wave_disk_stream::read(void* data, unsigned long size)
	{
		return ::read(*m_stream, data, size);
	}

	class t_wave : public t_abstract_sound
	{
	public:
		t_wave(t_counted_ptr<t_abstract_resource_file> file, int offset);

		virtual char const*                   get_extension() const;
		virtual t_counted_ptr<t_sound_stream> get_stream() const;
		virtual bool                          is_mp3() const;
		virtual bool                          read(std::streambuf& stream);

	protected:
		t_counted_ptr<t_abstract_resource_file> m_file;
		t_shared_array<char>                    m_data; // NULL if the sound stays on the disk
		int                                     m_offset;
	}; // SIZE(t_wave, 0x34)

	VA(0x0085d4e0, 0xa6)
	t_wave::t_wave(t_counted_ptr<t_abstract_resource_file> file, int offset)
		: m_file(file)
	{
		m_offset = offset;
	}

	VA(0x0085d640, 0x6)
	char const* t_wave::get_extension() const
	{
		return "wav";
	}

	VA(0x0085d650, 0x1a8)
	t_counted_ptr<t_sound_stream> t_wave::get_stream() const
	{
		if (m_data != NULL)
			return new t_wave_stream(m_data, m_size);

		t_shared_ptr<std::streambuf> stream = m_file->get_stream(m_offset);
		t_sound_header               header;

		get<unsigned char>(*stream);
		header.read(*stream);
		return new t_wave_disk_stream(stream);
	}

	bool t_wave::is_mp3() const
	{
		return false;
	}

	VA(0x0085d800, 0x7a)
	bool t_wave::read(std::streambuf& stream)
	{
		if (!t_sound_header::read(stream))
			return false;
		if (m_size < k_maximum_size_in_memory)
		{
			m_data = new char[m_size];
			::read(stream, m_data.get(), m_size);
		}
		return true;
	}

	class t_mp3 : public t_abstract_sound
	{
	public:
		t_mp3(t_counted_ptr<t_abstract_resource_file> file, int offset);

		virtual char const*                   get_extension() const;
		virtual t_counted_ptr<t_sound_stream> get_stream() const;
		virtual bool                          is_mp3() const;
		virtual bool                          read(std::streambuf& stream);

	protected:
		t_counted_ptr<t_abstract_resource_file> m_file;
		int                                     m_compressed_size;
		int                                     m_offset;
	}; // SIZE(t_mp3, 0x2c)

	VA(0x0085d880, 0x9f)
	t_mp3::t_mp3(t_counted_ptr<t_abstract_resource_file> file, int offset)
		: m_file(file)
	{
		m_offset = offset;
	}

	VA(0x0085d9a0, 0x6)
	char const* t_mp3::get_extension() const
	{
		return "mp3";
	}

	class t_mp3_data_stream : public t_mp3_data
	{
	public:
		t_mp3_data_stream(t_shared_ptr<std::streambuf> stream, int size);

		virtual long read(void* data, long size);

	protected:
		int                          m_size; // what is left
		t_shared_ptr<std::streambuf> m_stream;
	}; // SIZE(t_mp3_data_stream, 0x14)

	// Retail bug: the limit for the stream is the size of the expanded samples, not that of
	// the compressed data, which nothing uses after it is read. So only the end of the
	// resource stops the decoder.
	VA(0x0085d9b0, 0x1a3)
	t_counted_ptr<t_sound_stream> t_mp3::get_stream() const
	{
		t_shared_ptr<std::streambuf> stream = m_file->get_stream(m_offset);
		t_sound_header               header;

		get<unsigned char>(*stream);
		header.read(*stream);
		get<unsigned long>(*stream);
		return new t_mp3_stream(new t_mp3_data_stream(stream, m_size), *this);
	}

	bool t_mp3::is_mp3() const
	{
		return true;
	}

	VA(0x0085db60, 0x59)
	bool t_mp3::read(std::streambuf& stream)
	{
		if (!t_sound_header::read(stream))
			return false;
		m_compressed_size = get<unsigned long>(stream);
		return true;
	}

	VA(0x0085dbc0, 0x6)
	char const* t_sound_cache_data::get_prefix() const
	{
		return t_resource_traits<t_sound>::prefix;
	}

	VA(0x0085dbd0, 0x21c)
	t_sound* t_sound_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		bool is_mp3 = get<unsigned char>(stream) != 0;

		if (is_mp3)
		{
			t_counted_ptr<t_mp3> sound = new t_mp3(m_file, m_offset);

			if (!sound->read(stream))
				return NULL;
			return new t_sound(sound);
		}

		t_counted_ptr<t_wave> sound = new t_wave(m_file, m_offset);

		if (!sound->read(stream))
			return NULL;
		return new t_sound(sound);
	}
}

VA(0x0085ddf0, 0xa8)
t_sound_cache::t_sound_cache(std::string const& name)
	: t_abstract_cache<t_sound>(new t_sound_cache_data(name))
{
}

namespace
{
	VA(0x0085dfb0, 0x7d)
	t_mp3_data_stream::t_mp3_data_stream(t_shared_ptr<std::streambuf> stream, int size)
		: m_stream(stream)
	{
		m_size = size;
	}

	VA(0x0085e0d0, 0x34)
	long t_mp3_data_stream::read(void* data, long size)
	{
		if (m_size == 0)
			return 0;
		if (size > m_size)
			size = m_size;

		int result = ::read(*m_stream, data, size);

		m_size -= result;
		return result;
	}
}
