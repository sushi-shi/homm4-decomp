#include "precompiled.h"

#include "sound.h"

#include <windows.h>

#include <dsound.h>
#include <assert.h>
#include <math.h>
#include <string.h>

#include <vector>

#include "data_lock.h"
#include "direct_sound_wrapper.h"
#include "game_time.h"
#include "handler.h"
#include "mp3_stream.h"
#include "operating_system_interface.h"
#include "streambuf_operators.h"
#include "thread.h"

DATA_AT(0x00994708)
char const t_resource_traits<t_sound>::prefix[] = "sound";
// Dead in retail (never read): the readers of the two formats have texts of their own.
DATA_AT(0x00994710)
char const t_resource_traits<t_sound>::wave_extension[] = "wav";
DATA_AT(0x00994714)
char const t_resource_traits<t_sound>::mp3_extension[] = "mp3";

// Dead in retail (never read): the format of the main buffer, below, has numbers of its own.
namespace
{
	DATA_AT(0x00a81d88)
	int k_sample_rate = 44100;
	DATA_AT(0x00a81d8c)
	int k_bit_per_sample = 16;
	DATA_AT(0x00a81d90)
	int k_number_of_channels = 2;
	DATA_AT(0x00a81d94)
	int k_miles_open_ditital_driver_flags = 1;
}

namespace
{
	class t_sound_player;

	// Handlers to call when an event of Windows is set. Nothing adds one, the sounds are asked for
	// their position instead.
	//
	// Evidence: the debug build has a function create_events, which the game has not.
	class t_sync_list
	{
	public:
		~t_sync_list();

		void clear();
		void on_idle();

	protected:
		std::vector<HANDLE>    m_events;
		std::vector<t_handler> m_handlers;
	}; // SIZE(t_sync_list, 0x20)

	// Looks after the sounds that play, four times a second.
	class t_sound_thread : public t_thread
	{
	public:
		virtual unsigned long run();
	};
}

// The game's only connection to DirectSound, and the sounds that play.
class t_direct_sound_object : public t_direct_sound_wrapper_base
{
public:
	t_direct_sound_object();
	virtual ~t_direct_sound_object();

	virtual IDirectSound* const get_directsound_ptr();
	virtual _DIG_DRIVER* const  get_miles_digitial_driver();

	void                add(t_sound_player* player);
	IDirectSoundBuffer* create_buffer(WAVEFORMATEX* format, int size, int is_streamed);
	bool                is_shut_down() const;
	void                remove(t_sound_player* player);
	void                service_sounds();
	void                stop_sounds();

	t_data_lock& get_data_lock()
	{
		return m_data_lock;
	}

protected:
	IDirectSound*                               m_direct_sound;
	_DIG_DRIVER*                                m_miles_driver; // Dead in retail (never used): not even set
	bool                                        m_is_shut_down;
	bool                                        m_is_initialized;
	IDirectSoundBuffer*                         m_primary_buffer;
	std::vector<t_counted_ptr<t_sound_player> > m_players;
	t_data_lock                                 m_data_lock;
	t_sound_thread                              m_thread;
}; // SIZE(t_direct_sound_object, 0x34)

namespace
{
	// A sound with its buffer of DirectSound. A long sound plays its buffer in a loop: while one
	// half plays, the thread fills the other.
	class t_sound_player : public t_playing_sound
	{
	public:
		t_sound_player(t_sound const& sound);
		virtual ~t_sound_player();

		virtual int  get_balance() const;
		virtual int  get_volume() const;
		virtual int  get_type() const;
		virtual void fade_out(bool release);
		virtual bool is_fading_out() const;
		virtual void play(int volume, bool loop, bool fade_in);
		virtual void set_balance(int balance);
		virtual void set_volume(int volume, bool fade);
		virtual void stop(bool release);

		void update();

	protected:
		void close_buffer();
		void create_buffer();
		void fill_buffer(int start, int end);
		void fill_first_half();
		void fill_second_half();
		void on_stop();

		int                                  m_bytes_left;
		t_sync_list                          m_sync_list;
		IDirectSoundBuffer*                  m_buffer;
		int                                  m_buffer_size;
		bool                                 m_is_finished;  // the half that was filled last holds only silence
		int                                  m_last_position; // where the sound ends in the buffer
		unsigned long                        m_fade_time;
		IDirectSoundNotify*                  m_notify;       // always NULL
		int                                  m_half_size;
		bool                                 m_is_streamed;
		int                                  m_half_size_percent; // Dead in retail (never read)
		int                                  m_volume;
		int                                  m_target_volume;
		t_counted_ptr<t_direct_sound_object> m_direct_sound;
	}; // SIZE(t_sound_player, 0x74)
}

VA(0x0085b150, 0x7)
t_direct_sound_wrapper_base::~t_direct_sound_wrapper_base()
{
}

IDirectSound* const t_direct_sound_wrapper_base::get_directsound_ptr()
{
	return NULL;
}

_DIG_DRIVER* const t_direct_sound_wrapper_base::get_miles_digitial_driver()
{
	return NULL;
}

VA(0x0085b160, 0x148)
t_direct_sound_object::t_direct_sound_object()
{
	m_is_initialized = false;
	m_primary_buffer = NULL;
	m_is_shut_down = false;
	m_direct_sound = NULL;

	HRESULT result = DirectSoundCreate(NULL, &m_direct_sound, NULL);

	if (result != DS_OK || m_direct_sound == NULL)
	{
		m_direct_sound = NULL;
		return;
	}
	m_direct_sound->SetCooperativeLevel(t_operating_system_interface::get_game_windows_handle(), DSSCL_PRIORITY);

	DSBUFFERDESC buffer_description;

	memset(&buffer_description, 0, sizeof(buffer_description));
	buffer_description.dwSize = sizeof(buffer_description);
	buffer_description.dwFlags = DSBCAPS_PRIMARYBUFFER;
	m_direct_sound->CreateSoundBuffer(&buffer_description, &m_primary_buffer, NULL);

	WAVEFORMATEX format;

	memset(&format, 0, sizeof(format));
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = 2;
	format.nSamplesPerSec = 44100;
	format.wBitsPerSample = 16;
	format.nBlockAlign = format.wBitsPerSample / 8 * format.nChannels;
	format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
	m_primary_buffer->SetFormat(&format);
	m_is_initialized = true;
}

VA(0x0085b300, 0x152)
t_direct_sound_object::~t_direct_sound_object()
{
	stop_sounds();
	m_thread.stop(true);
	t_mp3_stream::shutdown_asi_interface();
	if (m_direct_sound != NULL && m_is_initialized)
	{
		m_direct_sound->Release();
		m_direct_sound = NULL;
	}
}

bool t_direct_sound_object::is_shut_down() const
{
	return m_is_shut_down;
}

void t_direct_sound_object::stop_sounds()
{
	m_data_lock.lock();
	for (int i = m_players.size() - 1; i >= 0; i--)
		m_players[i]->stop(true);
	m_players.clear();
	m_data_lock.unlock();
	t_mp3_stream::shutdown_asi_interface();
	m_is_shut_down = true;
}

void t_direct_sound_object::add(t_sound_player* player)
{
	m_data_lock.lock();
	m_players.push_back(player);
	m_data_lock.unlock();
	m_thread.start();
}

IDirectSound* const t_direct_sound_object::get_directsound_ptr()
{
	return m_direct_sound;
}

_DIG_DRIVER* const t_direct_sound_object::get_miles_digitial_driver()
{
	return m_miles_driver;
}

VA(0x0085b460, 0xdb)
void t_direct_sound_object::remove(t_sound_player* player)
{
	t_data_locker locker(m_data_lock);

	for (int i = 0; i < m_players.size(); i++)
	{
		if (m_players[i].get() == player)
		{
			m_players.erase(m_players.begin() + i);
			return;
		}
	}
}

VA(0x0085b540, 0x7a)
void t_direct_sound_object::service_sounds()
{
	t_data_locker locker(m_data_lock);

	for (int i = m_players.size() - 1; i >= 0; i--)
		m_players[i]->update();
}

// Dead in retail (never read): is_streamed.
//
// Evidence: in the debug build the flags are a constant of this function, and create_buffer of the
// player hands over a bool of its own as the third argument, m_is_streamed or m_is_finished.
IDirectSoundBuffer* t_direct_sound_object::create_buffer(WAVEFORMATEX* format, int size, int is_streamed)
{
	DSBUFFERDESC        description;
	IDirectSoundBuffer* buffer;

	assert(m_direct_sound != NULL);
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
	description.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPOSITIONNOTIFY
	                    | DSBCAPS_GLOBALFOCUS | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_LOCDEFER;
	description.dwBufferBytes = size;
	description.lpwfxFormat = format;
	if (FAILED(m_direct_sound->CreateSoundBuffer(&description, &buffer, NULL)))
		return NULL;
	return buffer;
}

VA(0x0085b5d0, 0x7c)
static t_direct_sound_object& get_direct_sound()
{
	DATA_AT(0x00ac7068)
	static t_counted_ptr<t_direct_sound_object> direct_sound = new t_direct_sound_object;

	return *direct_sound;
}

VA(0x0085b5c0, 0x5)
t_direct_sound_wrapper_base& get_directsound_wrapper()
{
	return get_direct_sound();
}

namespace
{
	VA(0x0085b660, 0x3a)
	unsigned long t_sound_thread::run()
	{
		while (!stop_requested())
		{
			get_direct_sound().service_sounds();
			Sleep(250);
		}
		return 0;
	}
}

VA(0x0085b6a0, 0x1e)
t_sound_header::t_sound_header()
{
	m_bits_per_sample = 0;
	m_channels = 0;
	m_samples_per_second = 0;
	m_size = 0;
	m_unknown_c = 1;
}

// A version of 16 bits, then the numbers. The game knows version 0 only.
//
//      0         2      3          4                    8      12        14
//      +---------+------+----------+--------------------+------+---------+
//      | version | bits | channels | samples per second | size | unknown |
//      +---------+------+----------+--------------------+------+---------+
VA(0x0085b6c0, 0x15c)
bool t_sound_header::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version > 0)
		return false;
	m_bits_per_sample = get<unsigned char>(stream);
	m_channels = get<unsigned char>(stream);
	m_samples_per_second = get<unsigned long>(stream);
	m_size = get<unsigned long>(stream);
	m_unknown_c = get<unsigned short>(stream);
	return true;
}

namespace
{
	VA(0x0085b820, 0xf0)
	t_sync_list::~t_sync_list()
	{
		clear();
	}

	void t_sync_list::clear()
	{
		for (int i = 0; i < m_events.size(); i++)
			CloseHandle(m_events[i]);
		m_events.clear();
		m_handlers.clear();
	}

	void t_sync_list::on_idle()
	{
		if (m_events.size() == 0)
			return;
		for (int i = 0; i < m_events.size(); i++)
		{
			unsigned long result = WaitForSingleObject(m_events[i], 0);

			if (result == WAIT_OBJECT_0)
				m_handlers[i]();
		}
	}
}

VA(0x0085b910, 0xd0)
t_playing_sound::t_playing_sound(t_sound const& sound)
	: m_sound(sound)
{
	m_stream = m_sound.m_sound->get_stream();
	m_loop = false;
	m_is_playing = false;
	m_unknown_a = false;
	m_release = true;
	m_priority = 0;
	m_state = k_play_state_none;
	m_type = 0;
}

namespace
{
	VA(0x0085ba70, 0x155)
	t_sound_player::t_sound_player(t_sound const& sound)
		: t_playing_sound(sound)
	{
		m_direct_sound = &get_direct_sound();
		assert(m_direct_sound.get() != NULL);
		m_is_streamed = true;
		m_is_finished = false;
		m_buffer_size = m_sound.m_sound->get_samples_per_second() * m_sound.m_sound->get_channels()
			* m_sound.m_sound->get_bits_per_sample() / 4 * 2;
		if (m_buffer_size >= m_sound.m_sound->get_size())
		{
			m_is_streamed = false;
			m_buffer_size = m_sound.m_sound->get_size();
		}
		m_half_size = m_buffer_size / 2;
		m_half_size_percent = m_half_size * 0.01;
		m_bytes_left = m_sound.m_sound->get_size();
		m_volume = m_target_volume = DSBVOLUME_MIN;
		m_notify = NULL;
		m_buffer = NULL;
		m_state = k_play_state_none;
		m_type = 0;
	}

	VA(0x0085bbf0, 0x1cc)
	t_sound_player::~t_sound_player()
	{
		if (m_direct_sound->is_shut_down())
			return;

		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_notify != NULL)
			m_notify->Release();
		if (m_buffer != NULL)
			m_buffer->Release();
	}

	VA(0x0085bdc0, 0x2f5)
	void t_sound_player::create_buffer()
	{
		if (strcmp(m_sound.m_sound->get_extension(), "mp3") == 0)
			m_type = 0;

		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_buffer != NULL)
			return;

		m_buffer = NULL;
		m_state = k_play_state_none;

		WAVEFORMATEX format;

		memset(&format, 0, sizeof(format));
		format.wFormatTag = WAVE_FORMAT_PCM;
		format.nChannels = m_sound.m_sound->get_channels();
		format.nSamplesPerSec = m_sound.m_sound->get_samples_per_second();
		format.wBitsPerSample = m_sound.m_sound->get_bits_per_sample();
		format.nBlockAlign = format.wBitsPerSample / 8 * format.nChannels;
		format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;
		m_last_position = m_bytes_left % m_buffer_size;
		m_buffer = get_direct_sound().create_buffer(&format, m_buffer_size, m_is_streamed);
		assert(m_buffer != NULL);
		if (m_is_streamed)
			fill_first_half();
		else
			fill_buffer(0, m_buffer_size);
	}

	void t_sound_player::close_buffer()
	{
		if (m_direct_sound->is_shut_down())
			return;

		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_notify != NULL)
		{
			m_notify->Release();
			m_notify = NULL;
		}
		if (m_buffer != NULL)
		{
			m_buffer->Release();
			m_buffer = NULL;
		}
		m_sync_list.clear();
	}

	VA(0x0085c0c0, 0xda)
	int t_sound_player::get_balance() const
	{
		if (!m_is_playing)
			return DSBPAN_CENTER;

		t_data_locker locker(get_direct_sound().get_data_lock());
		long          balance;

		m_buffer->GetPan(&balance);
		return balance;
	}

	VA(0x0085c1a0, 0x4)
	int t_sound_player::get_type() const
	{
		return m_type;
	}

	VA(0x0085c1b0, 0xbc)
	int t_sound_player::get_volume() const
	{
		if (!m_is_playing)
			return DSBVOLUME_MIN;

		t_data_locker locker(get_direct_sound().get_data_lock());

#ifdef _DEBUG
		// The debug build asks DirectSound as well. The assertion's words are ours.
		long volume;

		m_buffer->GetVolume(&volume);
		assert(volume == m_volume);
#endif
		return m_volume;
	}

	VA(0x0085c270, 0xc6)
	void t_sound_player::set_balance(int balance)
	{
		if (!m_is_playing)
			return;

		t_data_locker locker(get_direct_sound().get_data_lock());

		m_buffer->SetPan(balance);
	}

	VA(0x0085c340, 0xdf)
	void t_sound_player::set_volume(int volume, bool fade)
	{
		if (!m_is_playing)
			return;

		t_data_locker locker(get_direct_sound().get_data_lock());

		m_target_volume = volume;
		m_fade_time = get_time();
		if (!fade)
		{
			m_volume = volume;
			assert(volume >= DSBVOLUME_MIN && volume <= DSBVOLUME_MAX);
			m_buffer->SetVolume(volume);
		}
	}

	void t_sound_player::on_stop()
	{
		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_is_playing)
		{
			m_is_playing = false;
			get_direct_sound().remove(this);
		}
	}

	void t_sound_player::fill_first_half()
	{
		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_last_position == m_half_size && m_is_finished)
		{
			stop(true);
			return;
		}
		if (m_is_finished)
			stop(true);
		else
			fill_buffer(0, m_half_size);
	}

	void t_sound_player::fill_second_half()
	{
		t_data_locker locker(get_direct_sound().get_data_lock());

		if (m_last_position == 0 && m_is_finished)
		{
			stop(true);
			return;
		}
		if (m_is_finished)
			stop(true);
		else
			fill_buffer(m_half_size, m_buffer_size);
	}

	VA(0x0085c420, 0x21f)
	void t_sound_player::play(int volume, bool loop, bool fade_in)
	{
		t_data_locker locker(get_direct_sound().get_data_lock());

		m_loop = loop;
		m_target_volume = volume;
		m_fade_time = get_time();
		if (volume <= DSBVOLUME_MIN)
		{
			stop(true);
			return;
		}
		if (m_is_playing)
		{
			if (!fade_in)
			{
				m_volume = volume;
				assert(m_volume >= DSBVOLUME_MIN && m_volume <= DSBVOLUME_MAX);
				m_buffer->SetVolume(m_volume);
			}
		}
		else
		{
			if (fade_in)
				m_volume = DSBVOLUME_MIN;
			else
				m_volume = volume;
			if (m_buffer == NULL)
				create_buffer();
			assert(m_buffer != NULL);
			assert(m_volume >= DSBVOLUME_MIN && m_volume <= DSBVOLUME_MAX);
			m_buffer->SetVolume(m_volume);

			int flags = DSBPLAY_TERMINATEBY_PRIORITY;

			if (m_loop || m_is_streamed)
				flags |= DSBPLAY_LOOPING;
			m_is_playing = SUCCEEDED(m_buffer->Play(0, m_priority, flags));
			if (m_is_playing)
				get_direct_sound().add(this);
		}
	}

	VA(0x0085c640, 0x2a6)
	void t_sound_player::stop(bool release)
	{
		if (m_buffer == NULL)
			return;

		t_data_locker locker(get_direct_sound().get_data_lock());

		m_release = release;
		if (!m_is_playing)
			return;
		m_buffer->Stop();
		m_is_playing = false;
		if (release)
			close_buffer();
		get_direct_sound().remove(this);
	}

	// Writes samples into a part of the buffer, and silence behind the end of the sound.
	//
	// Retail bug: the silence is always 0. In samples of 8 bits that is the lowest value, and the
	// middle is 128. So the end of such a sound jumps to the edge, and back when the player stops,
	// if the sound is longer than the buffer and does not loop.
	//
	// Evidence: seven sounds of 8 bits are longer. Five belong to places on the map and loop, one
	// has a name that no spell has (spell.evilhour), and the last one is spell.armageddon with 5.5
	// seconds.
	VA(0x0085c8f0, 0x1d2)
	void t_sound_player::fill_buffer(int start, int end)
	{
		int           size = end - start;
		t_data_locker locker(get_direct_sound().get_data_lock());
		void*         data_1;
		void*         data_2;
		unsigned long size_1;
		unsigned long size_2;

		m_buffer->Lock(start, size, &data_1, &size_1, &data_2, &size_2, 0);
		assert(size_2 == 0);
		assert(size_1 == size);
		if (size > m_bytes_left)
			size = m_bytes_left;
		m_bytes_left -= size;
		m_stream->read(data_1, size);
		if (m_loop && m_bytes_left == 0)
		{
			m_stream = m_sound.m_sound->get_stream();
			m_bytes_left = m_sound.m_sound->get_size();
		}
		if (size < size_1)
		{
			char* data = static_cast<char*>(data_1) + size;
			int   rest = size_1 - size;

			if (m_loop)
			{
				// Evidence: place and length of the assertion are those of the debug build,
				// the words are ours.
				assert(rest <= m_bytes_left);
				m_stream->read(data, rest);
				m_bytes_left -= rest;
			}
			else
				memset(data, 0, rest);
		}
		m_buffer->Unlock(data_1, size_1, data_2, size_2);
		if (size == 0 && !m_loop)
			m_is_finished = true;
	}

	VA(0x0085cad0, 0xc3)
	void t_sound_player::fade_out(bool release)
	{
		t_data_locker locker(get_direct_sound().get_data_lock());

		m_release = release;
		m_target_volume = DSBVOLUME_MIN;
		m_fade_time = get_time();
	}

	VA(0x0085cba0, 0x1a)
	bool t_sound_player::is_fading_out() const
	{
		return m_target_volume < m_volume || m_target_volume == DSBVOLUME_MIN;
	}

	// Between two steps of the volume. It is never reached: update() does one step at a time, and
	// the thread calls it every quarter of a second. So the steps are 250 apart.
	int const k_fade_delay = 100;

	VA(0x0085cbc0, 0x417)
	void t_sound_player::update()
	{
		t_data_locker                 locker(get_direct_sound().get_data_lock());
		t_counted_ptr<t_sound_player> self(this); // so that this object lives until the end of the function
		int                           difference = m_target_volume - m_volume;

		if (difference != 0 && elapsed_time(m_fade_time) >= k_fade_delay)
		{
			m_fade_time += k_fade_delay;

			int step = (-m_volume >> 1) + 20;

			if (difference > 0)
			{
				if (step > difference)
					step = difference;
			}
			else
			{
				step = -step;
				if (step < difference)
					step = difference;
			}
			m_volume += step;
			if (m_volume <= DSBVOLUME_MIN)
			{
				stop(true);
				return;
			}
			m_buffer->SetVolume(m_volume);
		}

		unsigned long play_position;
		unsigned long write_position;
		unsigned long status;

		// The buffer holds four seconds of a long sound and plays round and round. While one half
		// is heard, the other one is filled; the state says which half the player waits for:
		//
		//      0                  m_half_size          m_buffer_size
		//      +-------------------+-------------------+
		//      | playing > > >     | fill_second_half  |   k_play_state_first_half
		//      +-------------------+-------------------+
		//      | fill_first_half   | playing > > >     |   k_play_state_second_half
		//      +-------------------+-------------------+
		if (m_is_streamed)
		{
			switch (m_state)
			{
			case k_play_state_first_half:
				m_buffer->GetCurrentPosition(&play_position, &write_position);
				if (play_position < m_half_size)
				{
					m_state = k_play_state_second_half;
					fill_second_half();
				}
				break;
			case k_play_state_second_half:
				m_buffer->GetCurrentPosition(&play_position, &write_position);
				if (play_position > m_half_size)
				{
					m_state = k_play_state_first_half;
					fill_first_half();
				}
				break;
			case k_play_state_none:
				m_state = k_play_state_first_half;
				break;
			}
		}
		if (m_is_playing)
		{
			if (m_buffer->GetStatus(&status) == DS_OK && (status & DSBSTATUS_PLAYING) == 0)
				on_stop();
		}
		m_sync_list.on_idle();
	}
}

VA(0x0085cff0, 0x18e)
t_counted_ptr<t_playing_sound> t_sound::play(int volume, bool loop, bool fade_in) const
{
	if (m_sound.get() == NULL || get_direct_sound().get_directsound_ptr() == NULL)
		return NULL;

	t_counted_ptr<t_sound_player> player = new t_sound_player(m_sound.get());

	player->play(volume, loop, fade_in);
	return player;
}

namespace
{
	DATA_AT(0x00994718)
	double const k_log_2 = 0.69314718055994530942;
}

// Each halving of the volume takes 1000 hundredths of a decibel away:
//
//      volume       0      1     12     25     50    100
//      result  -10000  -6643  -3058  -2000  -1000      0
VA(0x0085d180, 0x37)
int get_millibel_volume(int volume)
{
	if (volume <= 0)
		return DSBVOLUME_MIN;
	if (volume >= 100)
		return DSBVOLUME_MAX;
	return log(volume * 0.01) / k_log_2 * 1000.0;
}

VA(0x0085d1c0, 0x49)
int get_linear_volume(int volume)
{
	if (volume <= DSBVOLUME_MIN)
		return 0;
	if (volume >= DSBVOLUME_MAX)
		return 100;
	return exp(volume * k_log_2 / 1000.0) * 100.0;
}

VA(0x0085d210, 0xab)
void stop_all_sounds()
{
	get_direct_sound().stop_sounds();
}
