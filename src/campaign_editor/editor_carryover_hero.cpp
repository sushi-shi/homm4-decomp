#include "precompiled.h"
#include <utility>

#include "editor_carryover_hero.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	i32 const k_version = 2;

	t_editor_adv_object_type_registration<t_editor_carryover_hero> const k_registration(k_adv_object_carryover_hero);
}

t_editor_carryover_hero::t_editor_carryover_hero(t_editor_carryover_hero const& other)
	: t_editor_stationary_adv_object(other), t_editor_playable_adv_object(other), t_editor_hero_holder(other),
	  t_editor_abstract_scriptable_hero(other), t_editor_patroller(other), m_hero_name(other.m_hero_name),
	  m_events(other.m_events)
{
	if (other.m_patrol_info.get() != NULL)
		m_patrol_info.reset(new t_editor_patrol_info(*other.m_patrol_info));
}

void t_editor_carryover_hero::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_carryover_hero::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_carryover_hero::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_carryover_hero(*this));
}

void t_editor_carryover_hero::enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const
{
	if (!m_hero_name.empty())
		client.receive(m_hero_name);
}

void t_editor_carryover_hero::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	if (!m_hero_name.empty())
		::export_text(stream, m_hero_name);
	m_events.export_text(stream);
}

void t_editor_carryover_hero::get_alignments(t_alignment_set& result) const
{
	result.set();
}

t_editor_hero_events& t_editor_carryover_hero::get_events()
{
	return m_events;
}

t_editor_hero_events const& t_editor_carryover_hero::get_events() const
{
	return m_events;
}

t_editor_adv_object& t_editor_carryover_hero::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_carryover_hero::get_object() const
{
	return *this;
}

t_editor_patrol_info const* t_editor_carryover_hero::get_patrol_info() const
{
	return m_patrol_info.get();
}

t_player_color t_editor_carryover_hero::get_player_color() const
{
	return get_owner();
}

bool t_editor_carryover_hero::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || !m_hero_name.empty() || m_events.has_text();
}

void t_editor_carryover_hero::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		if (!m_hero_name.empty())
			::import_text(stream).swap(m_hero_name);
		m_events.import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_carryover_hero, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

std::unique_ptr<t_editor_patrol_info> t_editor_carryover_hero::release_patrol_info()
{
	return std::unique_ptr<t_editor_patrol_info>(m_patrol_info.release());
}

// The owner and the name came with version 1, the patrol and the events with version 2.
bool t_editor_carryover_hero::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;

		std::string    name;
		t_player_color owner;

		if (version >= 1)
		{
			owner = t_player_color(get<u8>(stream));
			if (owner < 0 || owner >= k_player_color_count)
				return false;
			if (!read_string16(stream, name))
				return false;
		}
		else
			owner = k_player_gray;

		t_editor_hero_events              events;
		t_owned_ptr<t_editor_patrol_info> patrol_info;

		if (version >= 2)
		{
			if (get<bool>(stream))
			{
				patrol_info.reset(
				    new t_editor_patrol_info(t_editor_patrol_info::k_type_guard, k_default_guard_radius));
				if (!::read(stream, *patrol_info))
					return false;
			}
			t_editor_hero_events(stream, 0).swap(events);
		}
		set_owner(owner);
		m_hero_name.swap(name);
		m_events.swap(events);
		m_patrol_info.swap(patrol_info);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	catch (t_editor_hero_events::t_read_failure const&)
	{
		return false;
	}
	return true;
}

void t_editor_carryover_hero::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_playable_adv_object::set_owner(owner);
}

void t_editor_carryover_hero::set_patrol_info(std::unique_ptr<t_editor_patrol_info> info)
{
	m_patrol_info = std::move(info);
}

bool t_editor_carryover_hero::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		put<u8>(stream, get_owner());
		if (!write_string16(stream, m_hero_name))
			return false;
		if (m_patrol_info.get() != NULL)
		{
			put(stream, true);
			if (!::write(stream, *m_patrol_info))
				return false;
		}
		else
			put(stream, false);
		if (!m_events.write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
