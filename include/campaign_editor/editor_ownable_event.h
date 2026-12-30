// The events of what a player can own on the editor's map. They happen only for some of the
// players.
//
// Evidence: RTTI names the template, its instances and traits, and the continuous
// event base. The owner filter and member names are ours. The filter copies
// both masks at 0x005026a0. A compiler-generated copy changes 0x0050b0d0.
// For the continuous event base it changes the insertion at 0x005120b0.
#ifndef EDITOR_OWNABLE_EVENT_H
#define EDITOR_OWNABLE_EVENT_H

#include <algorithm>
#include <bitset>

#include "editor_continuous_event.h"
#include "editor_discrete_event.h"
#include "editor_timed_event.h"
#include "editor_triggerable_event.h"
#include "event_player_type.h"
#include "player_color.h"
#include "streambuf_operators.h"

// The owners for whom an event happens.
class t_editor_ownable_event_base
{
public:
	typedef std::bitset<k_player_color_count>      t_player_set; // by color, and the neutral one
	typedef std::bitset<k_event_player_type_count> t_player_type_set;

	t_editor_ownable_event_base();
	t_editor_ownable_event_base(t_editor_ownable_event_base const& other)
		: m_players(other.m_players), m_player_types(other.m_player_types)
	{
	}
	~t_editor_ownable_event_base()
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
	void swap(t_editor_ownable_event_base& other)
	{
		std::swap(m_players, other.m_players);
		std::swap(m_player_types, other.m_player_types);
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_ownable_event_base const& left, t_editor_ownable_event_base const& right);

private:
	t_player_set      m_players;
	t_player_type_set m_player_types;
}; // SIZE(t_editor_ownable_event_base, 0x8)

inline bool operator==(t_editor_ownable_event_base const& left, t_editor_ownable_event_base const& right)
{
	return left.m_players == right.m_players
	    && left.m_player_types == right.m_player_types;
}

class t_editor_ownable_continuous_event_base : public t_editor_continuous_event
{
public:
	t_editor_ownable_continuous_event_base()
		: m_run_only_during_owners_turn(true)
	{
	}
	t_editor_ownable_continuous_event_base(std::streambuf& stream, int version);

	t_editor_ownable_continuous_event_base(t_editor_ownable_continuous_event_base const& other)
		: t_editor_continuous_event(other), m_run_only_during_owners_turn(other.m_run_only_during_owners_turn)
	{
	}

	bool get_run_only_during_owners_turn() const
	{
		return m_run_only_during_owners_turn;
	}
	bool read(std::streambuf& stream, int version);
	void set_run_only_during_owners_turn(bool only_during_owners_turn)
	{
		m_run_only_during_owners_turn = only_during_owners_turn;
	}
	void swap(t_editor_ownable_continuous_event_base& other)
	{
		t_editor_continuous_event::swap(other);
		std::swap(m_run_only_during_owners_turn, other.m_run_only_during_owners_turn);
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_ownable_continuous_event_base const& left, t_editor_ownable_continuous_event_base const& right);

private:
	bool m_run_only_during_owners_turn;
}; // SIZE(t_editor_ownable_continuous_event_base, 0x18)

inline bool operator==(t_editor_ownable_continuous_event_base const& left, t_editor_ownable_continuous_event_base const& right)
{
	return static_cast<t_editor_continuous_event const&>(left) == static_cast<t_editor_continuous_event const&>(right)
	    && left.m_run_only_during_owners_turn == right.m_run_only_during_owners_turn;
}

// The version that an event has in the file, and those of its two parts that belong to it.
struct t_editor_ownable_built_in_event_traits
{
	static int get_version();
	static int get_base_version(int version);
	static int get_ownable_version(int version);
};

struct t_editor_ownable_timed_event_traits
{
	static int get_version();
	static int get_base_version(int version);
	static int get_ownable_version(int version);
};

struct t_editor_ownable_triggerable_event_traits
{
	static int get_version();
	static int get_base_version(int version);
	static int get_ownable_version(int version);
};

struct t_editor_ownable_continuous_event_traits
{
	static int get_version();
	static int get_base_version(int version);
	static int get_ownable_version(int version);
};

template <class t_base, class t_traits>
class t_editor_ownable_event : public t_base, public t_editor_ownable_event_base
{
public:
	typedef typename t_base::t_import_error t_base_import_error;

	t_editor_ownable_event()
	{
	}
	t_editor_ownable_event(std::streambuf& stream);

	t_editor_ownable_event const& operator=(t_editor_ownable_event const& other);

	void import_text(std::istream& stream);
	bool read(std::streambuf& stream);
	void swap(t_editor_ownable_event& other);
	bool write(std::streambuf& stream) const;
};

template <class t_base, class t_traits>
t_editor_ownable_event<t_base, t_traits> const& t_editor_ownable_event<t_base, t_traits>::operator=(t_editor_ownable_event const& other)
{
	t_editor_ownable_event(other).swap(*this);
	return *this;
}

template <class t_base, class t_traits>
void t_editor_ownable_event<t_base, t_traits>::swap(t_editor_ownable_event& other)
{
	t_base::swap(other);
	t_editor_ownable_event_base::swap(other);
}

template <class t_base, class t_traits>
inline bool operator==(t_editor_ownable_event<t_base, t_traits> const& left, t_editor_ownable_event<t_base, t_traits> const& right)
{
	return static_cast<t_base const&>(left) == static_cast<t_base const&>(right)
	    && static_cast<t_editor_ownable_event_base const&>(left) == static_cast<t_editor_ownable_event_base const&>(right);
}

template <class t_base, class t_traits>
t_editor_ownable_event<t_base, t_traits>::t_editor_ownable_event(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > t_traits::get_version())
			throw t_editor_script_event::t_read_failure();
		if (!t_base::read(stream, t_traits::get_base_version(version))
		    || !t_editor_ownable_event_base::read(stream, t_traits::get_ownable_version(version)))
			throw t_editor_script_event::t_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_editor_script_event::t_read_failure();
	}
}

template <class t_base, class t_traits>
void t_editor_ownable_event<t_base, t_traits>::import_text(std::istream& stream)
{
	try
	{
		t_base::import_text(stream);
	}
	catch (t_base_import_error const&)
	{
		throw t_typed_import_text_error<t_editor_ownable_event, t_base_import_error>();
	}
}

template <class t_base, class t_traits>
bool t_editor_ownable_event<t_base, t_traits>::read(std::streambuf& stream)
{
	try
	{
		t_editor_ownable_event(stream).swap(*this);
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

template <class t_base, class t_traits>
bool t_editor_ownable_event<t_base, t_traits>::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, t_traits::get_version());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_base::write(stream) && t_editor_ownable_event_base::write(stream);
}

typedef t_editor_ownable_event<t_editor_discrete_event, t_editor_ownable_built_in_event_traits>       t_editor_ownable_built_in_event;
typedef t_editor_ownable_event<t_editor_timed_event, t_editor_ownable_timed_event_traits>             t_editor_ownable_timed_event;
typedef t_editor_ownable_event<t_editor_triggerable_event, t_editor_ownable_triggerable_event_traits> t_editor_ownable_triggerable_event;
typedef t_editor_ownable_event<t_editor_ownable_continuous_event_base, t_editor_ownable_continuous_event_traits>
	t_editor_ownable_continuous_event;

#endif
