#include "stdafx.h"

#include "editor_random_monster.h"

#include "adv_object_model.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "map_version.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = k_random_monster_map_version_with_strength;

	t_editor_adv_object_type_registration<t_editor_random_monster> const k_registration(k_adv_object_random_monster);
	t_editor_adv_object_type_registration<t_editor_random_random_monster> const k_random_registration(k_adv_object_random_random_monster);
}

VA(0x005889c0, 0x190)
t_editor_random_monster_base::t_editor_random_monster_base(t_editor_random_monster_base const& other)
	: t_editor_stationary_adv_object(other), t_editor_linked_object(other), t_editor_abstract_scriptable_army(other),
	  t_editor_patroller(other), m_events(other.m_events), m_minimum_strength(other.m_minimum_strength),
	  m_maximum_strength(other.m_maximum_strength)
{
	if (other.m_patrol_info.get() != NULL)
		m_patrol_info.reset(new t_editor_patrol_info(*other.m_patrol_info));
}

VA(0x00588c60, 0x25)
void t_editor_random_monster_base::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	t_editor_linked_object::export_text(stream);
	m_events.export_text(stream);
}

VA(0x00588c90, 0x2f)
bool t_editor_random_monster_base::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || t_editor_linked_object::has_text() || m_events.has_text();
}

VA(0x00588cc0, 0xbf)
void t_editor_random_monster_base::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		t_editor_linked_object::import_text(stream);
		m_events.import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_monster_base, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// The events came with version 2, the patrol with version 3 and the strength with version 4.
VA(0x00588ef0, 0x288)
bool t_editor_random_monster_base::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;

		t_owned_ptr<t_editor_patrol_info> patrol_info;

		if (version >= k_random_monster_map_version_with_patrol && get<bool>(stream))
		{
			patrol_info.reset(
			    new t_editor_patrol_info(t_editor_patrol_info::k_type_guard, k_default_guard_radius));
			if (!::read(stream, *patrol_info))
				return false;
		}

		t_editor_army_events events;

		if (version >= k_random_monster_map_version_with_events)
			t_editor_army_events(stream, 0).swap(events);
		if (!t_editor_linked_object::read(stream))
			return false;

		int minimum_strength;
		int maximum_strength;

		if (version >= k_random_monster_map_version_with_strength)
		{
			minimum_strength = get<long>(stream);
			if (minimum_strength < 0)
				return false;
			maximum_strength = get<long>(stream);
			if (maximum_strength < minimum_strength || (minimum_strength > 0) != (maximum_strength > 0))
				return false;
		}
		else
		{
			minimum_strength = 0;
			maximum_strength = 0;
		}
		m_events.swap(events);
		m_patrol_info.swap(patrol_info);
		m_minimum_strength = minimum_strength;
		m_maximum_strength = maximum_strength;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	catch (t_editor_army_events::t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00589180, 0x1f)
std::auto_ptr<t_editor_patrol_info> t_editor_random_monster_base::release_patrol_info()
{
	return std::auto_ptr<t_editor_patrol_info>(m_patrol_info.release());
}

VA(0x005891a0, 0x51)
void t_editor_random_monster_base::set_patrol_info(std::auto_ptr<t_editor_patrol_info> info)
{
	m_patrol_info = info;
}

VA(0x00589200, 0x18d)
bool t_editor_random_monster_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		if (m_patrol_info.get() != NULL)
		{
			put(stream, true);
			if (!::write(stream, *m_patrol_info))
				return false;
		}
		else
			put(stream, false);
		if (!m_events.write(stream) || !t_editor_linked_object::write(stream))
			return false;
		put<long>(stream, m_minimum_strength);
		put<long>(stream, m_maximum_strength);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_patrol_info const* t_editor_random_monster_base::get_patrol_info() const
{
	return m_patrol_info.get();
}

std::string t_editor_random_monster_base::get_linked_object_name() const
{
	return get_name();
}

VA(0x00589390, 0x4)
t_editor_army_events& t_editor_random_monster_base::get_events()
{
	return m_events;
}

t_editor_army_events const& t_editor_random_monster_base::get_events() const
{
	return m_events;
}

VA(0x005893a0, 0x24)
void t_editor_random_monster::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005893d0, 0x24)
void t_editor_random_monster::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00589400, 0xd8)
std::auto_ptr<t_abstract_adv_object> t_editor_random_monster::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_monster(*this));
}

int t_editor_random_monster::get_level() const
{
	return get_model().get_qualified_type().major_subtype() + 1;
}

VA(0x005895f0, 0x24)
void t_editor_random_random_monster::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00589620, 0x24)
void t_editor_random_random_monster::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00589650, 0xd8)
std::auto_ptr<t_abstract_adv_object> t_editor_random_random_monster::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_random_monster(*this));
}
