#include "va.h"

#include "editor_army.h"

#include <stdexcept>
#include <string>

#include "adv_actor_model.h"
#include "adv_actor_model_cache.h"
#include "cached_ptr.h"
#include "editor_adv_object_visitor.h"
#include "editor_army_stack_visitor.h"
#include "editor_army_troops.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "hero_class_properties.h"
#include "map_version.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "string_insensitive_compare.h"
#include "town_type.h"

namespace
{
	int const k_version = k_army_map_version_with_start_creatures;

	class t_stack_model_name_getter : private t_editor_army_stack_visitor
	{
	public:
		std::string get(t_editor_army_stack const& stack);

	private:
		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

		std::string m_name;
	};
}

VA(0x0055f8b0, 0xb2)
std::string t_stack_model_name_getter::get(t_editor_army_stack const& stack)
{
	stack.accept(*this);

	std::string result;

	result.swap(m_name);
	return result;
}

VA(0x0055f970, 0x95)
void t_stack_model_name_getter::visit(t_editor_creature_stack const& stack)
{
	get_adv_model_name(stack.get_creature_type()).swap(m_name);
}

VA(0x0055fa10, 0x105)
void t_stack_model_name_getter::visit(t_editor_hero const& hero)
{
	t_hero_class hero_class = hero.get_class();
	t_gender     gender = hero.get_gender();

	if (hero_class == k_random_hero_class || gender == k_gender_unknown)
		m_name = "hero.Random Hero";
	else
	{
		t_town_type alignment = get_alignment(hero_class);
		bool        is_caster = is_spellcaster(hero_class);

		get_adv_model_name(alignment, gender == k_gender_male, is_caster).swap(m_name);
	}
}

namespace
{
	VA(0x0055fb20, 0x1b8)
	t_cached_ptr<t_adv_actor_model> get_actor_model(std::string const& name)
	{
		t_cached_ptr<t_adv_actor_model> model = get_adv_actor_model_cache(name).get();

		if (model.get() == NULL)
			throw std::runtime_error("");
		return model;
	}
}

// In version 4 a guard at the default radius means no patrol. Version 5 adds a presence flag.
VA(0x0055fce0, 0x194)
std::auto_ptr<t_editor_patrol_info> read_patrol_info(std::streambuf& stream, int version)
{
	std::auto_ptr<t_editor_patrol_info> result;

	if (version >= k_army_map_version_with_optional_patrol)
	{
		if (get<bool>(stream))
		{
			result = std::auto_ptr<t_editor_patrol_info>(
			    new t_editor_patrol_info(t_editor_patrol_info::k_type_guard, k_default_guard_radius));
			if (!::read(stream, *result))
				throw t_streambuf_read_failure();
		}
	}
	else if (version >= k_army_map_version_with_patrol)
	{
		t_editor_patrol_info info(t_editor_patrol_info::k_type_guard, k_default_guard_radius);

		if (!::read(stream, info))
			throw t_streambuf_read_failure();
		if (info.get_type() != t_editor_patrol_info::k_type_guard || info.get_radius() != k_default_guard_radius)
			result = std::auto_ptr<t_editor_patrol_info>(new t_editor_patrol_info(info));
	}
	return result;
}

VA(0x005600e0, 0x96)
inline std::string get_model_name(t_editor_army_stack const& stack)
{
	t_stack_model_name_getter getter;

	return getter.get(stack);
}

// The ship if the army has one, and otherwise its first stack.
VA(0x00560010, 0xcb)
inline std::string get_model_name(t_editor_army_troops const& troops, t_town_type boat_type)
{
	if (boat_type != k_town_none)
		return std::string("ships.") + k_town_keyword[boat_type];

	for (t_owned_ptr<t_editor_army_stack> const* slot = troops.begin();; slot++)
	{
		t_editor_army_stack const* stack = slot->get();

		if (stack != NULL)
			return get_model_name(*stack);
	}
}

class t_editor_army::t_impl
{
public:
	class t_read_failure : public std::exception
	{
	};

	t_impl(t_editor_army* army);
	t_impl(t_editor_army* army, std::auto_ptr<t_editor_army_stack> stack);
	t_impl(t_editor_army* army, t_town_type boat_type);
	t_impl(t_editor_army* army, std::streambuf& stream, int version); // throws t_read_failure
	t_impl(t_editor_army* army, t_impl const& other);

	void create_model()
	{
		get_model_name(m_troops, m_boat_type).swap(m_model_name);
		m_model = get_actor_model(m_model_name);
	}
	void load_model()
	{
		m_model = get_actor_model(m_model_name);
	}
	void set_boat_type(t_town_type boat_type)
	{
		m_boat_type = boat_type;
		update_model();
	}
	void update_highlight();
	void update_model();

	t_editor_army*                    m_army;
	t_editor_army_troops              m_troops;
	std::string                       m_model_name;
	t_cached_ptr<t_adv_actor_model>   m_model;
	t_owned_ptr<t_editor_patrol_info> m_patrol_info; // NULL without a patrol
	t_editor_army_events              m_events;
	t_town_type                       m_boat_type; // k_town_none on land
	t_ai_importance                   m_ai_importance;
	bool                              m_add_start_creatures;
}; // SIZE(t_editor_army::t_impl, 0x4c)

VA(0x0055fe80, 0x185)
t_editor_army::t_impl::t_impl(t_editor_army* army)
	: m_army(army), m_boat_type(k_town_none)
{
	m_troops.set_stack(0, std::auto_ptr<t_editor_army_stack>(new t_editor_creature_stack(k_creature_air_elemental, 0)));
	create_model();
	m_ai_importance = k_ai_importance_normal;
	m_add_start_creatures = false;
}

VA(0x00560180, 0x149)
t_editor_army::t_impl::t_impl(t_editor_army* army, std::auto_ptr<t_editor_army_stack> stack)
	: m_army(army), m_boat_type(k_town_none)
{
	m_troops.set_stack(0, stack);
	create_model();
	m_ai_importance = k_ai_importance_normal;
	m_add_start_creatures = false;
}

VA(0x005602d0, 0x104)
t_editor_army::t_impl::t_impl(t_editor_army* army, t_town_type boat_type)
	: m_army(army), m_boat_type(boat_type)
{
	create_model();
	m_ai_importance = k_ai_importance_normal;
	m_add_start_creatures = false;
}

// Chosen for the match, not proven: the map reader gets the name and calls load_model separately.
//
// Evidence: calling create_model here loses an unwind state. Calling load_model in create_model
// loses one in the constructors for a new army and an army with one stack.
VA(0x005603e0, 0x3a2)
t_editor_army::t_impl::t_impl(t_editor_army* army, std::streambuf& stream, int version)
	: m_army(army)
{
	try
	{
		if (version >= k_army_map_version_with_all_stacks)
		{
			if (!m_troops.read(stream))
				throw t_read_failure();
		}
		else
		{
			int const summary_only = get<unsigned char>(stream);

			if (summary_only == 0)
			{
				if (!m_troops.read(stream))
					throw t_read_failure();
			}
			else if (summary_only == 1)
			{
				if (!m_troops.read_stack(stream))
					throw t_read_failure();
			}
			else
				throw t_read_failure();
		}
		m_patrol_info = read_patrol_info(stream, version);
		if (version >= k_army_map_version_with_events)
			t_editor_army_events(stream, 0).swap(m_events);
		if (version >= k_army_map_version_with_boat)
		{
			m_boat_type = t_town_type(get<signed char>(stream));
			if (m_boat_type != k_town_none && (m_boat_type < 0 || m_boat_type >= k_town_type_count))
				throw t_read_failure();
		}
		else
			m_boat_type = k_town_none;
		if (version < k_army_map_version_with_ai_importance)
			m_ai_importance = k_ai_importance_normal;
		else
			m_ai_importance = t_ai_importance(get<unsigned char>(stream));
		if (version < k_army_map_version_with_start_creatures)
			m_add_start_creatures = false;
		else
			m_add_start_creatures = get<unsigned char>(stream) != 0;
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
	catch (t_editor_army_events::t_read_failure const&)
	{
		throw t_read_failure();
	}
	get_model_name(m_troops, m_boat_type).swap(m_model_name);
	load_model();
}

VA(0x005607b0, 0x120)
t_editor_army::t_impl::t_impl(t_editor_army* army, t_impl const& other)
	: m_army(army), m_troops(other.m_troops), m_model_name(other.m_model_name), m_model(other.m_model),
	  m_events(other.m_events), m_boat_type(other.m_boat_type), m_ai_importance(other.m_ai_importance),
	  m_add_start_creatures(other.m_add_start_creatures)
{
	if (other.m_patrol_info.get() != NULL)
		m_patrol_info.reset(new t_editor_patrol_info(*other.m_patrol_info));
}

VA(0x005608d0, 0x169)
void t_editor_army::t_impl::update_model()
{
	std::string name;

	get_model_name(m_troops, m_boat_type).swap(name);
	if (string_insensitive_compare(name, m_model_name) != 0)
	{
		m_model = get_actor_model(name);
		m_model_name.swap(name);
		m_army->on_model_changed();
	}
}

void t_editor_army::t_impl::update_highlight()
{
	m_army->enable_highlight(!m_troops.is_empty() && m_army->get_owner() == k_player_gray);
}

VA(0x00560a40, 0x1ac)
t_editor_army::t_editor_army()
	: m_impl(new t_impl(this))
{
	t_editor_army::set_owner(k_player_gray);
}

VA(0x00560c90, 0x1e8)
t_editor_army::t_editor_army(std::auto_ptr<t_editor_army_stack> stack)
	: m_impl(new t_impl(this, stack))
{
	t_editor_army::set_owner(k_player_gray);
}

VA(0x00560e80, 0x1b1)
t_editor_army::t_editor_army(t_town_type boat_type)
	: m_impl(new t_impl(this, boat_type))
{
	t_editor_army::set_owner(k_player_gray);
}

VA(0x00561040, 0x17c)
t_editor_army::t_editor_army(t_editor_army const& other)
	: t_editor_adv_actor(other), t_editor_playable_adv_object(other), t_editor_hero_holder(other),
	  t_editor_abstract_scriptable_army(other), t_editor_patroller(other), m_impl(new t_impl(this, *other.m_impl))
{
}

VA(0x005611c0, 0x14a)
t_editor_army::~t_editor_army()
{
}

VA(0x00561310, 0x24)
void t_editor_army::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_adv_actor::accept(visitor);
}

VA(0x00561340, 0x24)
void t_editor_army::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_adv_actor::accept(visitor);
}

VA(0x00561370, 0x7a)
std::auto_ptr<t_abstract_adv_object> t_editor_army::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_army(*this));
}

VA(0x005613f0, 0x12)
void t_editor_army::enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const
{
	::enumerate_hero_names(m_impl->m_troops, client);
}

VA(0x00561410, 0x20)
void t_editor_army::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_editor_abstract_scriptable_army::enumerate_script_actions(client);
	::enumerate_script_actions(m_impl->m_troops, client);
}

VA(0x00561430, 0x20)
void t_editor_army::enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_editor_abstract_scriptable_army::enumerate_triggerable_event_names(client);
	::enumerate_triggerable_event_names(m_impl->m_troops, client);
}

VA(0x00561450, 0x2c)
void t_editor_army::export_text(std::ostream& stream) const
{
	t_editor_adv_object::export_text(stream);
	::export_text(stream, m_impl->m_troops);
	m_impl->m_events.export_text(stream);
}

VA(0x00561480, 0x13)
void t_editor_army::get_alignments(t_alignment_set& result) const
{
	m_impl->m_troops.get_alignments(result);
}

VA(0x005614a0, 0x7)
bool t_editor_army::get_add_start_creatures() const
{
	return m_impl->m_add_start_creatures;
}

VA(0x005614b0, 0x7)
t_editor_patrol_info const* t_editor_army::get_patrol_info() const
{
	return m_impl->m_patrol_info.get();
}

VA(0x005614c0, 0x9)
t_player_color t_editor_army::get_player_color() const
{
	return get_owner();
}

VA(0x005614d0, 0x7)
t_adv_actor_model const& t_editor_army::get_model() const
{
	return *m_impl->m_model;
}

VA(0x005614e0, 0x4)
t_editor_adv_object& t_editor_army::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_army::get_object() const
{
	return *this;
}

VA(0x005614f0, 0x7)
t_town_type t_editor_army::get_boat_type() const
{
	return m_impl->m_boat_type;
}

VA(0x00561500, 0x7)
t_editor_army_troops const& t_editor_army::get_troops() const
{
	return m_impl->m_troops;
}

VA(0x00561510, 0x12a)
std::string t_editor_army::get_name() const
{
	return m_impl->m_model_name;
}

VA(0x00561640, 0x35)
bool t_editor_army::has_text() const
{
	return t_editor_adv_object::has_text() || ::has_text(m_impl->m_troops) || m_impl->m_events.has_text();
}

VA(0x00561680, 0xc6)
void t_editor_army::import_text(std::istream& stream)
{
	try
	{
		t_editor_adv_object::import_text(stream);
		::import_text(stream, m_impl->m_troops);
		m_impl->m_events.import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_army, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

VA(0x00561a30, 0x11)
bool t_editor_army::is_playable() const
{
	return !m_impl->m_troops.is_empty();
}

// Version 2 added the owner. Version 3 dropped the single-stack summary. The patrol came with
// version 4, events with 6, the ship with 7, importance with 8 and starting creatures with 9.
//
// Retail bug: set_owner updates the highlight from the old troops before the new ones take their
// place. An empty ship loaded into a new army can keep its highlight.
VA(0x00561a50, 0x1d0)
bool t_editor_army::read(std::streambuf& stream)
{
	t_player_color      owner = k_player_gray;
	t_owned_ptr<t_impl> new_impl;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1)
		{
			if (version >= k_army_map_version_with_owner)
			{
				owner = t_player_color(get<unsigned char>(stream));
				if (owner < 0 || owner >= k_player_color_count)
					return false;
			}
			try
			{
				new_impl.reset(new t_impl(this, stream, version));
			}
			catch (t_impl::t_read_failure const&)
			{
				return false;
			}
		}
		else
			new_impl.reset(new t_impl(this));
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	set_owner(owner);
	m_impl.swap(new_impl);
	return true;
}

VA(0x00561c20, 0x2a)
std::auto_ptr<t_editor_patrol_info> t_editor_army::release_patrol_info()
{
	return std::auto_ptr<t_editor_patrol_info>(m_impl->m_patrol_info.release());
}

VA(0x00561c50, 0xd)
void t_editor_army::set_add_start_creatures(bool add_start_creatures)
{
	m_impl->m_add_start_creatures = add_start_creatures;
}

VA(0x00561c60, 0x61)
void t_editor_army::set_patrol_info(std::auto_ptr<t_editor_patrol_info> info)
{
	m_impl->m_patrol_info = info;
}

VA(0x00561cd0, 0x12)
void t_editor_army::set_boat_type(t_town_type boat_type)
{
	m_impl->set_boat_type(boat_type);
}

// An army in the file. The numbers are the bytes:
//
//   version 2 | owner 1 | troops | patrol | events | boat 1 | AI importance 1 | start creatures 1
//
//   troops:   version 2 | slot | slot | slot | slot | slot | slot | slot
//   slot:     -1                         empty
//              0 | data of the creatures
//              1 | data of the hero
//   patrol:    0                         none
//              1 | type 1 | radius 1
//
// The numbers of the slots and the patrol have one byte.
VA(0x00561cf0, 0x205)
bool t_editor_army::write(std::streambuf& stream) const
{
	t_impl const& impl = *m_impl;

	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, get_owner());
		if (!impl.m_troops.write(stream))
			return false;
		if (impl.m_patrol_info.get() != NULL)
		{
			put(stream, true);
			if (!::write(stream, *impl.m_patrol_info))
				return false;
		}
		else
			put(stream, false);
		if (!impl.m_events.write(stream))
			return false;
		put<signed char>(stream, impl.m_boat_type);
		put<unsigned char>(stream, impl.m_ai_importance);
		put<unsigned char>(stream, impl.m_add_start_creatures);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00561f00, 0x5f)
void t_editor_army::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_playable_adv_object::set_owner(owner);
	m_impl->update_highlight();
}

VA(0x00561f60, 0x64)
void t_editor_army::set_troops(t_editor_army_troops& troops, t_town_type boat_type)
{
	t_impl& impl = *m_impl;

	impl.m_troops.swap(troops);
	impl.m_boat_type = boat_type;
	impl.update_model();
	impl.update_highlight();
}

VA(0x00561fd0, 0x5)
void t_editor_army::on_model_changed()
{
	t_editor_adv_actor::on_model_changed();
}

VA(0x00561fe0, 0x7)
t_editor_army_events& t_editor_army::get_events()
{
	return m_impl->m_events;
}

t_editor_army_events const& t_editor_army::get_events() const
{
	return m_impl->m_events;
}

VA(0x00561ff0, 0x7)
t_ai_importance t_editor_army::get_ai_importance() const
{
	return m_impl->m_ai_importance;
}

VA(0x00562000, 0xd)
void t_editor_army::set_ai_importance(t_ai_importance ai_importance)
{
	m_impl->m_ai_importance = ai_importance;
}
