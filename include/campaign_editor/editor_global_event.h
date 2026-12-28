// The events of the editor's map itself: what belongs to no object, or to a trigger on the map.
// Timed and placed ones happen only for some of the players.
//
// Evidence: the type information has t_editor_global_event with its four instances and their
// traits, the two bases, and the filter through its error. edit_global_event is a proven name of a
// file, so this one is named after the template. The names of the members are ours. The bases have
// an operator= and the template has none: the one that the lists of events call, 0x004fab90 for the
// timed ones, copies the base and nothing of the template. That the filter and the placed events
// have a written copy constructor, as the filter of the ownable events, shows in what this function
// and that of the placed ones, 0x004f7120, copy inline.
#ifndef EDITOR_GLOBAL_EVENT_H
#define EDITOR_GLOBAL_EVENT_H

#include <bitset>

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
	t_editor_global_player_filtered_event(std::streambuf& stream, int version);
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
	bool read(std::streambuf& stream, int version);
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
}; // SIZE(t_editor_global_player_filtered_event, 0x8)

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
	t_editor_global_timed_event_base(std::streambuf& stream, int version);

	t_editor_global_timed_event_base const& operator=(t_editor_global_timed_event_base const& other)
	{
		t_editor_global_timed_event_base(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, int version);
	void swap(t_editor_global_timed_event_base& other)
	{
		t_editor_timed_event::swap(other);
		t_editor_global_player_filtered_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
}; // SIZE(t_editor_global_timed_event_base, 0x50)

inline bool operator==(t_editor_global_timed_event_base const& left, t_editor_global_timed_event_base const& right)
{
	return static_cast<t_editor_timed_event const&>(left) == static_cast<t_editor_timed_event const&>(right)
	    && static_cast<t_editor_global_player_filtered_event const&>(left)
	           == static_cast<t_editor_global_player_filtered_event const&>(right);
}

// What a trigger on the map starts when somebody steps on it.
class t_editor_global_placed_event_base : public t_editor_discrete_event,
										  public t_editor_global_player_filtered_event,
										  public t_editor_named_event
{
public:
	t_editor_global_placed_event_base();
	t_editor_global_placed_event_base(std::streambuf& stream, int version);
	t_editor_global_placed_event_base(t_editor_global_placed_event_base const& other)
		: t_editor_discrete_event(other), t_editor_global_player_filtered_event(other), t_editor_named_event(other)
	{
	}

	t_editor_global_placed_event_base const& operator=(t_editor_global_placed_event_base const& other)
	{
		t_editor_global_placed_event_base(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, int version);
	void swap(t_editor_global_placed_event_base& other)
	{
		t_editor_discrete_event::swap(other);
		t_editor_global_player_filtered_event::swap(other);
		t_editor_named_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
}; // SIZE(t_editor_global_placed_event_base, 0x48)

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
	static int get_version();
	static int get_base_version(int version);
};

struct t_editor_global_placed_event_traits
{
	static int get_version();
	static int get_base_version(int version);
};

struct t_editor_global_timed_event_traits
{
	static int get_version();
	static int get_base_version(int version);
};

struct t_editor_global_triggerable_event_traits
{
	static int get_version();
	static int get_base_version(int version);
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
	void swap(t_editor_global_event& other)
	{
		t_base::swap(other);
	}
	bool write(std::streambuf& stream) const;
};

template <class t_base, class t_traits>
t_editor_global_event<t_base, t_traits>::t_editor_global_event(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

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
		put<unsigned short>(stream, t_traits::get_version());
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
