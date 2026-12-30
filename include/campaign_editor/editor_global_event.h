// The events of the editor's map itself: what belongs to no object, or to a trigger on the map.
// Timed and placed ones happen only for some of the players.
#ifndef EDITOR_GLOBAL_EVENT_H
#define EDITOR_GLOBAL_EVENT_H

#include <algorithm>
#include <bitset>

#include "fixed_ints.h"
#include "editor_continuous_event.h"
#include "editor_discrete_event.h"
#include "editor_timed_event.h"
#include "editor_triggerable_event.h"
#include "event_player_type.h"
#include "player_color.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

// The players for whom an event happens. In the file there must be one at least, and one kind.
class t_editor_global_player_filtered_event
{
public:
	typedef std::bitset<k_max_players>             t_player_set; // by color
	typedef std::bitset<k_event_player_type_count> t_player_type_set;

	class t_read_failure : public std::exception
	{
	};

	t_editor_global_player_filtered_event()
	{
		m_players.set();
		m_player_types.set();
	}
	t_editor_global_player_filtered_event(std::streambuf& stream, i32 version);
	t_editor_global_player_filtered_event(t_editor_global_player_filtered_event const& other)
		: m_players(other.m_players), m_player_types(other.m_player_types)
	{
	}
	~t_editor_global_player_filtered_event()
	{
	}

	t_player_set const& get_players() const
	{
		return m_players;
	}
	t_player_type_set const& get_player_types() const
	{
		return m_player_types;
	}
	bool read(std::streambuf& stream, i32 version);
	void set_players(t_player_set const& players)
	{
		m_players = players;
	}
	void set_player_types(t_player_type_set const& player_types)
	{
		m_player_types = player_types;
	}
	void swap(t_editor_global_player_filtered_event& other)
	{
		std::swap(m_players, other.m_players);
		std::swap(m_player_types, other.m_player_types);
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_global_player_filtered_event const& left, t_editor_global_player_filtered_event const& right);

private:
	t_player_set      m_players;
	t_player_type_set m_player_types;
};

inline bool operator==(t_editor_global_player_filtered_event const& left, t_editor_global_player_filtered_event const& right)
{
	return left.m_players == right.m_players
	    && left.m_player_types == right.m_player_types;
}

class t_editor_global_timed_event_base : public t_editor_timed_event, public t_editor_global_player_filtered_event
{
public:
	t_editor_global_timed_event_base()
	{
	}
	t_editor_global_timed_event_base(std::streambuf& stream, i32 version);

	t_editor_global_timed_event_base const& operator=(t_editor_global_timed_event_base const& other)
	{
		t_editor_global_timed_event_base(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, i32 version);
	void swap(t_editor_global_timed_event_base& other)
	{
		t_editor_timed_event::swap(other);
		t_editor_global_player_filtered_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
};

inline bool operator==(t_editor_global_timed_event_base const& left, t_editor_global_timed_event_base const& right)
{
	return static_cast<t_editor_timed_event const&>(left) == static_cast<t_editor_timed_event const&>(right)
	    && static_cast<t_editor_global_player_filtered_event const&>(left)
	           == static_cast<t_editor_global_player_filtered_event const&>(right);
}

// What a trigger on the map starts when somebody steps on it.
class t_editor_global_placed_event_base
	: public t_editor_discrete_event,
	  public t_editor_global_player_filtered_event,
	  public t_editor_named_event
{
public:
	t_editor_global_placed_event_base();
	t_editor_global_placed_event_base(std::streambuf& stream, i32 version);
	t_editor_global_placed_event_base(t_editor_global_placed_event_base const& other)
		: t_editor_discrete_event(other), t_editor_global_player_filtered_event(other), t_editor_named_event(other)
	{
	}

	t_editor_global_placed_event_base const& operator=(t_editor_global_placed_event_base const& other)
	{
		t_editor_global_placed_event_base(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, i32 version);
	void swap(t_editor_global_placed_event_base& other)
	{
		t_editor_discrete_event::swap(other);
		t_editor_global_player_filtered_event::swap(other);
		t_editor_named_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
};

inline bool operator==(t_editor_global_placed_event_base const& left, t_editor_global_placed_event_base const& right)
{
	return static_cast<t_editor_discrete_event const&>(left) == static_cast<t_editor_discrete_event const&>(right)
	    && static_cast<t_editor_global_player_filtered_event const&>(left)
	           == static_cast<t_editor_global_player_filtered_event const&>(right)
	    && static_cast<t_editor_named_event const&>(left) == static_cast<t_editor_named_event const&>(right);
}

// The version that an event has in the file, and that of its base that belongs to it.
struct t_editor_global_continuous_event_traits
{
	static i32 get_version();
	static i32 get_base_version(i32 version);
};

struct t_editor_global_placed_event_traits
{
	static i32 get_version();
	static i32 get_base_version(i32 version);
};

struct t_editor_global_timed_event_traits
{
	static i32 get_version();
	static i32 get_base_version(i32 version);
};

struct t_editor_global_triggerable_event_traits
{
	static i32 get_version();
	static i32 get_base_version(i32 version);
};

template <class t_base, class t_traits>
class t_editor_global_event : public t_base
{
public:
	typedef typename t_base::t_import_error t_base_import_error;

	t_editor_global_event()
	{
	}
	t_editor_global_event(std::streambuf& stream);

	void import_text(std::istream& stream);
	bool read(std::streambuf& stream);
	void swap(t_editor_global_event& other);
	bool write(std::streambuf& stream) const;
};

template <class t_base, class t_traits>
void t_editor_global_event<t_base, t_traits>::swap(t_editor_global_event& other)
{
	t_base::swap(other);
}

template <class t_base, class t_traits>
t_editor_global_event<t_base, t_traits>::t_editor_global_event(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > t_traits::get_version())
			throw t_editor_script_event::t_read_failure();
		if (!t_base::read(stream, t_traits::get_base_version(version)))
			throw t_editor_script_event::t_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_editor_script_event::t_read_failure();
	}
}

template <class t_base, class t_traits>
void t_editor_global_event<t_base, t_traits>::import_text(std::istream& stream)
{
	try
	{
		t_base::import_text(stream);
	}
	catch (t_base_import_error const&)
	{
		throw t_typed_import_text_error<t_editor_global_event, t_base_import_error>();
	}
}

template <class t_base, class t_traits>
bool t_editor_global_event<t_base, t_traits>::read(std::streambuf& stream)
{
	try
	{
		t_editor_global_event(stream).swap(*this);
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

template <class t_base, class t_traits>
bool t_editor_global_event<t_base, t_traits>::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, t_traits::get_version());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_base::write(stream);
}

typedef t_editor_global_event<t_editor_continuous_event, t_editor_global_continuous_event_traits>     t_editor_global_continuous_event;
typedef t_editor_global_event<t_editor_global_placed_event_base, t_editor_global_placed_event_traits> t_editor_global_placed_event;
typedef t_editor_global_event<t_editor_global_timed_event_base, t_editor_global_timed_event_traits>   t_editor_global_timed_event;
typedef t_editor_global_event<t_editor_triggerable_event, t_editor_global_triggerable_event_traits>   t_editor_global_triggerable_event;

#endif
