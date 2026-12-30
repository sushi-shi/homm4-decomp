#include "va.h"

#include "editor_town.h"

#include "adv_object_model.h"
#include "campaign_editor_strings.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_event_lists.h"
#include "editor_script_action_io.h"
#include "editor_script_enumeration_client.h"
#include "map_version.h"
#include "owned_ptr.h"
#include "spell_set.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_town_version = k_town_map_version_with_spells;
	int const k_random_town_version = k_random_town_map_version_with_link;
	int const k_state_version = k_abstract_town_map_version_with_ai_importance;

	// The game reads no town as old as these.
	int const k_state_version_with_events = 4; // the built-in and the timed ones
	int const k_state_version_with_named_events = 5; // the triggerable and the continuous ones

	t_editor_adv_object_type_registration<t_editor_town> const        k_town_registration(k_adv_object_town);
	t_editor_adv_object_type_registration<t_editor_random_town> const k_random_town_registration(k_adv_object_random_town);

	t_script_context const k_built_in_event_context[k_town_scriptable_event_count] =
	{
		k_script_context_town_and_enemy,
		k_script_context_town_and_enemy,
		k_script_context_town_and_enemy,
		k_script_context_town_and_visitor
	};
}

struct t_editor_town_base::t_data
{
	t_data();
	t_data(t_data const& other);

	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const;

	std::string                       m_name;
	t_owned_ptr<t_editor_army_troops> m_garrison;
	t_owned_ptr<t_building_states>    m_buildings;
	bool                              m_has_fort; // only without m_buildings
	t_built_in_event_vector           m_built_in_events;
	t_timed_event_vector              m_timed_events;
	t_triggerable_event_vector        m_triggerable_events;
	t_continuous_event_vector         m_continuous_events;
	bool                              m_has_custom_skills;
	t_skill_set                       m_allowed_skills;
	t_skill_set                       m_required_skills;
	t_ai_importance                   m_ai_importance;

private:
	bool read_ai_importance(std::streambuf& stream, int version);
	bool read_buildings(std::streambuf& stream, int version);
	bool read_built_in_events(std::streambuf& stream, int version);
	bool read_continuous_events(std::streambuf& stream, int version);
	bool read_garrison(std::streambuf& stream);
	bool read_skills(std::streambuf& stream, int version);
	bool read_timed_events(std::streambuf& stream, int version);
	bool read_triggerable_and_continuous_events(std::streambuf& stream, int version);
	bool read_triggerable_events(std::streambuf& stream, int version);
	bool write_buildings(std::streambuf& stream) const;
	bool write_built_in_events(std::streambuf& stream) const;
	bool write_continuous_events(std::streambuf& stream) const;
	bool write_garrison(std::streambuf& stream) const;
	bool write_skills(std::streambuf& stream) const;
	bool write_timed_events(std::streambuf& stream) const;
	bool write_triggerable_events(std::streambuf& stream) const;
}; // SIZE(t_editor_town_base::t_data, 0x144)

// What a map says of a town, before the town takes it.
class t_editor_town_base::t_state
{
public:
	class t_read_failure
	{
	};

	t_state()
	{
	}
	t_state(std::streambuf& stream);

	bool read(std::streambuf& stream);
	bool read(std::streambuf& stream, int version);

	t_player_color              m_owner;
	t_copy_on_write_ptr<t_data> m_data;
}; // SIZE(t_editor_town_base::t_state, 0x8)

VA(0x005b6b60, 0x11c)
t_editor_town_base::t_data::t_data()
	: m_has_fort(false), m_has_custom_skills(false), m_allowed_skills(~t_skill_set()), m_ai_importance(k_ai_importance_normal)
{
}

VA(0x005b6c80, 0x29d)
t_editor_town_base::t_data::t_data(t_data const& other)
	: m_name(other.m_name),
	  m_has_fort(other.m_has_fort),
	  m_built_in_events(other.m_built_in_events),
	  m_timed_events(other.m_timed_events),
	  m_triggerable_events(other.m_triggerable_events),
	  m_continuous_events(other.m_continuous_events),
	  m_has_custom_skills(other.m_has_custom_skills),
	  m_allowed_skills(other.m_allowed_skills),
	  m_required_skills(other.m_required_skills),
	  m_ai_importance(other.m_ai_importance)
{
	if (other.m_garrison.get() != NULL)
		m_garrison.reset(new t_editor_army_troops(*other.m_garrison));
	if (other.m_buildings.get() != NULL)
		m_buildings.reset(new t_building_states(*other.m_buildings));
}

VA(0x005b6f20, 0x2f7)
bool t_editor_town_base::t_data::read(std::streambuf& stream, int version)
{
	try
	{
		if ((version >= k_abstract_town_map_version_with_garrison && !(read_string16(stream, m_name) && read_garrison(stream)))
		    || !read_buildings(stream, version) || !read_built_in_events(stream, version) || !read_timed_events(stream, version)
		    || !read_triggerable_and_continuous_events(stream, version) || !read_skills(stream, version)
		    || !read_ai_importance(stream, version))
			return false;
		return true;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
}

// What all towns have in the file, behind a version in two bytes and the owner in one:
//
//   name | garrison | buildings | events: built-in, timed, triggerable, continuous | skills
//   | AI importance 1
//
//   garrison:    0                        the usual one
//                1 | troops
//   buildings:   0 | whether it has a fort
//                1 | built | legal        a bit for each building
//   skills:      0                        whatever the game chooses
//                1 | allowed | required
//
// Each kind of events has its count in two bytes in front, but the built-in ones have none.
VA(0x005b7220, 0x2d8)
bool t_editor_town_base::t_data::write(std::streambuf& stream) const
{
	try
	{
		if (!write_string16(stream, m_name) || !write_garrison(stream) || !write_buildings(stream)
		    || !write_built_in_events(stream) || !write_timed_events(stream) || !write_triggerable_events(stream)
		    || !write_continuous_events(stream) || !write_skills(stream))
			return false;
		put<unsigned char>(stream, m_ai_importance);
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}

// Before version 3 a map said nothing of the buildings.
//
// A town with buildings of its own has two sets of bits, one bit for each building:
//
//   built   legal   state of the building
//     1       1     built
//     0       1     not built
//     0       0     disabled
//     1       0     an error, and the town cannot be read
VA(0x005b7500, 0x299)
bool t_editor_town_base::t_data::read_buildings(std::streambuf& stream, int version)
{
	if (version < k_abstract_town_map_version_with_buildings)
		return true;
	if (get<unsigned char>(stream))
	{
		m_buildings.reset(new t_building_states);

		t_building_states& buildings = *m_buildings;
		std::bitset<k_town_building_count> const built_buildings = get_bitset<k_town_building_count>(stream);
		std::bitset<k_town_building_count> const legal_buildings = get_bitset<k_town_building_count>(stream);

		for (int building = 0; building < k_town_building_count; ++building)
		{
			bool is_built = built_buildings[building];
			bool is_legal = legal_buildings[building];

			if (!is_legal && is_built)
				return false;
			if (!is_legal)
				buildings[building] = k_building_disabled;
			else
				buildings[building] = is_built ? k_building_built : k_building_not_built;
		}
	}
	else
		m_has_fort = get<unsigned char>(stream) != 0;
	return true;
}

VA(0x005b77a0, 0x1bd)
bool t_editor_town_base::t_data::read_continuous_events(std::streambuf& stream, int version)
{
	int count = get<unsigned short>(stream);

	m_continuous_events.reserve(count);
	try
	{
		while (count > 0)
		{
			m_continuous_events.push_back(t_editor_ownable_continuous_event(stream));
			--count;
		}
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b7960, 0x223)
bool t_editor_town_base::t_data::read_triggerable_events(std::streambuf& stream, int version)
{
	int count = get<unsigned short>(stream);

	m_triggerable_events.reserve(count);
	try
	{
		while (count > 0)
		{
			m_triggerable_events.push_back(t_editor_ownable_triggerable_event(stream));
			--count;
		}
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

// Version 5 had the triggerable and the continuous events in one list.
VA(0x005b7b90, 0x3c0)
bool t_editor_town_base::t_data::read_triggerable_and_continuous_events(std::streambuf& stream, int version)
{
	if (version < k_state_version_with_named_events)
		return true;
	if (version >= k_abstract_town_map_version_with_separate_event_lists)
		return read_triggerable_events(stream, version) && read_continuous_events(stream, version);

	int count = get<unsigned short>(stream);

	while (count > 0)
	{
		int event_version = get<unsigned short>(stream);

		if (event_version != 0)
			return false;

		std::string name;

		if (!read_string16(stream, name))
			return false;

		bool                                  is_continuous = get<unsigned char>(stream) != 0;
		std::auto_ptr<t_editor_script_action> script = read_script_action(stream);

		if (script.get() == NULL)
			return false;
		if (is_continuous)
		{
			if (!is_valid_event_name(name))
				name = k_default_continuous_event_name_str;
			m_continuous_events.push_back(t_editor_ownable_continuous_event());

			t_editor_ownable_continuous_event& event = m_continuous_events.back();

			event.set_name(name);
			event.set_script(script);
		}
		else
		{
			if (!is_valid_event_name(name))
				name = k_default_triggerable_event_name_str;
			m_triggerable_events.push_back(t_editor_ownable_triggerable_event());

			t_editor_ownable_triggerable_event& event = m_triggerable_events.back();

			event.set_name(name);
			event.set_script(script);
		}
		--count;
	}
	return true;
}

VA(0x005b7f60, 0x23e)
bool t_editor_town_base::t_data::write_buildings(std::streambuf& stream) const
{
	if (m_buildings.get() != NULL)
	{
		put<bool>(stream, true);

		t_building_states const& buildings = *m_buildings;
		std::bitset<k_town_building_count> built_buildings;
		std::bitset<k_town_building_count> legal_buildings;

		for (int building = 0; building < k_town_building_count; ++building)
		{
			t_building_state state = buildings[building];

			built_buildings[building] = state == k_building_built;
			legal_buildings[building] = state != k_building_disabled;
		}
		put_bitset(stream, built_buildings);
		put_bitset(stream, legal_buildings);
	}
	else
	{
		put<bool>(stream, false);
		put<unsigned char>(stream, m_has_fort);
	}
	return true;
}

bool t_editor_town_base::t_data::write_garrison(std::streambuf& stream) const
{
	if (m_garrison.get() != NULL)
	{
		put<bool>(stream, true);
		return m_garrison->write(stream);
	}
	put<bool>(stream, false);
	return true;
}

bool t_editor_town_base::t_data::write_built_in_events(std::streambuf& stream) const
{
	t_built_in_event_vector::const_iterator const end = m_built_in_events.end();

	for (t_built_in_event_vector::const_iterator event = m_built_in_events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_town_base::t_data::write_timed_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_timed_events.size());

	t_timed_event_vector::const_iterator const end = m_timed_events.end();

	for (t_timed_event_vector::const_iterator event = m_timed_events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_town_base::t_data::write_triggerable_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_triggerable_events.size());

	t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_town_base::t_data::write_continuous_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_continuous_events.size());

	t_continuous_event_vector::const_iterator const end = m_continuous_events.end();

	for (t_continuous_event_vector::const_iterator event = m_continuous_events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_town_base::t_data::write_skills(std::streambuf& stream) const
{
	put<bool>(stream, m_has_custom_skills);
	return !m_has_custom_skills || (m_allowed_skills.write(stream) && m_required_skills.write(stream));
}

bool t_editor_town_base::t_data::read_garrison(std::streambuf& stream)
{
	if (get<unsigned char>(stream))
	{
		m_garrison.reset(new t_editor_army_troops);
		if (!m_garrison->read(stream))
			return false;
	}
	return true;
}

bool t_editor_town_base::t_data::read_built_in_events(std::streambuf& stream, int version)
{
	if (version < k_state_version_with_events)
		return true;

	t_built_in_event_vector::iterator const end = m_built_in_events.end();

	for (t_built_in_event_vector::iterator event = m_built_in_events.begin(); event != end; ++event)
		if (!(version < k_abstract_town_map_version_with_separate_event_lists ? read_old_script_event(stream, *event)
		                                                                      : event->read(stream)))
			return false;
	return true;
}

bool t_editor_town_base::t_data::read_timed_events(std::streambuf& stream, int version)
{
	if (version < k_state_version_with_events)
		return true;
	m_timed_events.resize(get<unsigned short>(stream));

	t_timed_event_vector::iterator const end = m_timed_events.end();

	for (t_timed_event_vector::iterator event = m_timed_events.begin(); event != end; ++event)
		if (!(version < k_abstract_town_map_version_with_separate_event_lists ? read_old_timed_event(stream, *event)
		                                                                      : event->read(stream)))
			return false;
	return true;
}

bool t_editor_town_base::t_data::read_skills(std::streambuf& stream, int version)
{
	if (version < k_abstract_town_map_version_with_school_skills)
	{
		m_has_custom_skills = false;
		m_allowed_skills = ~t_skill_set();
		m_required_skills.reset();
	}
	else
	{
		m_has_custom_skills = get<bool>(stream);
		if (m_has_custom_skills && (!m_allowed_skills.read(stream) || !m_required_skills.read(stream)))
			return false;
	}
	return true;
}

bool t_editor_town_base::t_data::read_ai_importance(std::streambuf& stream, int version)
{
	if (version < k_abstract_town_map_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = t_ai_importance(get<unsigned char>(stream));
	return true;
}

// Evidence: what it throws stands in front of the exception table of read() (0x007c2348), so it was
// compiled first. The compiler expands it in its only caller, and LINK dropped the body.
t_editor_town_base::t_state::t_state(std::streambuf& stream)
{
	if (!read(stream))
		throw t_read_failure();
}

VA(0x005b81a0, 0x156)
bool t_editor_town_base::t_state::read(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return read(stream, version);
}

// Retail bug: a map that ends right behind the version lets the exception of get() out, where any
// other error gives false.
bool t_editor_town_base::t_state::read(std::streambuf& stream, int version)
{
	if (version < 0 || version > k_state_version)
		return false;
	m_owner = t_player_color(get<unsigned char>(stream));
	return m_owner >= 0 && m_owner < k_player_color_count && m_data->read(stream, version);
}

VA(0x005b8300, 0x8)
t_script_context t_editor_town_base::get_script_context(int event)
{
	return k_built_in_event_context[event];
}

VA(0x005b8310, 0x134)
t_editor_town_base::t_editor_town_base(t_editor_town_base const& other)
	: t_editor_stationary_adv_object(other), t_editor_playable_adv_object(other), m_data(other.m_data)
{
}

VA(0x005b8480, 0x166)
t_editor_town_base::t_editor_town_base(std::string const& model_name)
	: t_editor_stationary_adv_object(model_name)
{
}

VA(0x005b85f0, 0x166)
t_editor_town_base::t_editor_town_base(t_resource_cache<t_adv_object_model> const& model)
	: t_editor_stationary_adv_object(model)
{
}

VA(0x005b8760, 0x169)
t_editor_town_base::~t_editor_town_base()
{
}

VA(0x005b88d0, 0x16)
void t_editor_town_base::enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const
{
	if (m_data->m_garrison.get() != NULL)
		::enumerate_hero_names(*m_data->m_garrison, client);
}

VA(0x005b88f0, 0xbf)
void t_editor_town_base::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_built_in_event_vector const& built_in_events = m_data->m_built_in_events;

	for (int event = 0; event < k_town_scriptable_event_count; ++event)
		client.receive(built_in_events[event].get_script(), get_script_context(event));
	enumerate_scripts(client, m_data->m_timed_events, k_script_context_town);
	enumerate_scripts(client, m_data->m_triggerable_events, k_script_context_town);
	enumerate_scripts(client, m_data->m_continuous_events, k_script_context_town);
	if (m_data->m_garrison.get() != NULL)
		::enumerate_script_actions(*m_data->m_garrison, client);
}

VA(0x005b89b0, 0x50)
void t_editor_town_base::enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_triggerable_event_vector const&          events = m_data->m_triggerable_events;
	t_triggerable_event_vector::const_iterator end = events.end();

	for (t_triggerable_event_vector::const_iterator event = events.begin(); event != end; ++event)
		client.receive(event->get_name());
	if (m_data->m_garrison.get() != NULL)
		::enumerate_triggerable_event_names(*m_data->m_garrison, client);
}

VA(0x005b8a00, 0xb4)
void t_editor_town_base::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);

	t_data const& data = *m_data;

	if (!data.m_name.empty())
		::export_text(stream, data.m_name);
	if (data.m_garrison.get() != NULL)
		::export_text(stream, *data.m_garrison);
	export_events(stream, data.m_built_in_events);
	export_events(stream, data.m_timed_events);
	export_events(stream, data.m_triggerable_events);
	export_events(stream, data.m_continuous_events);
}

VA(0x005b8ac0, 0xa)
t_ai_importance t_editor_town_base::get_ai_importance() const
{
	return m_data->m_ai_importance;
}

VA(0x005b8ad0, 0x9)
t_skill_set const& t_editor_town_base::get_allowed_skills() const
{
	return m_data->m_allowed_skills;
}

VA(0x005b8ae0, 0x7)
t_editor_town_base::t_building_states const* t_editor_town_base::get_buildings() const
{
	return m_data->m_buildings.get();
}

VA(0x005b8af0, 0x17)
t_editor_ownable_built_in_event const& t_editor_town_base::get_built_in_event(int event) const
{
	return m_data->m_built_in_events[event];
}

VA(0x005b8b10, 0x9)
t_editor_town_base::t_continuous_event_vector const& t_editor_town_base::get_continuous_events() const
{
	return m_data->m_continuous_events;
}

VA(0x005b8b20, 0x7)
bool t_editor_town_base::get_fort() const
{
	return m_data->m_has_fort;
}

VA(0x005b8b30, 0x7)
t_editor_army_troops const* t_editor_town_base::get_garrison() const
{
	return m_data->m_garrison.get();
}

VA(0x005b8b40, 0x7)
std::string const& t_editor_town_base::get_given_name() const
{
	return m_data->m_name;
}

VA(0x005b8b50, 0x4)
t_editor_adv_object& t_editor_town_base::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_town_base::get_object() const
{
	return *this;
}

VA(0x005b8b60, 0x9)
t_player_color t_editor_town_base::get_player_color() const
{
	return get_owner();
}

VA(0x005b8b70, 0x9)
t_editor_town_base::t_timed_event_vector const& t_editor_town_base::get_timed_events() const
{
	return m_data->m_timed_events;
}

VA(0x005b8b80, 0x9)
t_editor_town_base::t_triggerable_event_vector const& t_editor_town_base::get_triggerable_events() const
{
	return m_data->m_triggerable_events;
}

VA(0x005b8b90, 0x9)
t_skill_set const& t_editor_town_base::get_required_skills() const
{
	return m_data->m_required_skills;
}

VA(0x005b8ba0, 0xa)
bool t_editor_town_base::has_custom_skills() const
{
	return m_data->m_has_custom_skills;
}

VA(0x005b8bb0, 0xc9)
bool t_editor_town_base::has_text() const
{
	t_data const& data = *m_data;

	return t_editor_stationary_adv_object::has_text() || !data.m_name.empty()
	    || (data.m_garrison.get() != NULL && ::has_text(*data.m_garrison)) || have_text(data.m_built_in_events)
	    || have_text(data.m_timed_events) || have_text(data.m_triggerable_events) || have_text(data.m_continuous_events);
}

VA(0x005b8c80, 0x15c)
void t_editor_town_base::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);

		t_data& data = *m_data;

		if (!data.m_name.empty())
			::import_text(stream).swap(data.m_name);
		if (data.m_garrison.get() != NULL)
			::import_text(stream, *data.m_garrison);

		import_events(stream, data.m_built_in_events);
		import_events(stream, data.m_timed_events);
		import_events(stream, data.m_triggerable_events);
		import_events(stream, data.m_continuous_events);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_town_base, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

VA(0x005b8f50, 0x214)
bool t_editor_town_base::read(std::streambuf& stream)
{
	try
	{
		t_state state(stream);

		swap(state);
	}
	catch (t_state::t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b9320, 0x33)
void t_editor_town_base::set_ai_importance(t_ai_importance importance)
{
	m_data->m_ai_importance = importance;
}

VA(0x005b9360, 0x2e)
void t_editor_town_base::set_allowed_skills(t_skill_set const& skills)
{
	m_data->m_allowed_skills = skills;
}

VA(0x005b9390, 0xb2)
void t_editor_town_base::set_buildings(std::auto_ptr<t_building_states> buildings)
{
	t_data& data = *m_data;

	data.m_buildings = buildings;
	if (data.m_buildings.get() != NULL)
		data.m_has_fort = false;
}

VA(0x005b9450, 0x34)
void t_editor_town_base::set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event)
{
	m_data->m_built_in_events[event] = new_event;
}

VA(0x005b9490, 0x2d)
void t_editor_town_base::set_fort(bool fort)
{
	m_data->m_has_fort = fort;
}

VA(0x005b94c0, 0x61)
void t_editor_town_base::set_garrison(std::auto_ptr<t_editor_army_troops> garrison)
{
	m_data->m_garrison = garrison;
}

VA(0x005b9530, 0x147)
void t_editor_town_base::set_given_name(std::string const& name)
{
	m_data->m_name = name;
}

void t_editor_town_base::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_playable_adv_object::set_owner(owner);
}

VA(0x005b9680, 0x2e)
void t_editor_town_base::set_required_skills(t_skill_set const& skills)
{
	m_data->m_required_skills = skills;
}

VA(0x005b96b0, 0x33)
void t_editor_town_base::set_custom_skills(bool custom_skills)
{
	m_data->m_has_custom_skills = custom_skills;
}

VA(0x005b96f0, 0x69)
void t_editor_town_base::set_continuous_events(t_continuous_event_vector& events)
{
	m_data->m_continuous_events.swap(events);
	events.clear();
}

VA(0x005b9760, 0x69)
void t_editor_town_base::set_timed_events(t_timed_event_vector& events)
{
	m_data->m_timed_events.swap(events);
	events.clear();
}

VA(0x005b97d0, 0x69)
void t_editor_town_base::set_triggerable_events(t_triggerable_event_vector& events)
{
	m_data->m_triggerable_events.swap(events);
	events.clear();
}

void t_editor_town_base::swap(t_state& state)
{
	set_owner(state.m_owner);
	m_data.swap(state.m_data);
}

VA(0x005b9840, 0xdd)
bool t_editor_town_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_state_version);
		put<unsigned char>(stream, get_owner());
		if (!m_data->write(stream))
			return false;
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}

VA(0x005b9920, 0x21)
void t_editor_town::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_town_base::accept(visitor);
}

VA(0x005b9950, 0x21)
void t_editor_town::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_town_base::accept(visitor);
}

VA(0x005b9980, 0xf6)
std::auto_ptr<t_abstract_adv_object> t_editor_town::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_town(*this));
}

VA(0x005b9ac0, 0x42)
void t_editor_town::get_alignments(t_alignment_set& result) const
{
	result.reset();
	result.set(get_type());
}

t_two_way_facing t_editor_town::get_facing() const
{
	return t_two_way_facing(get_model().get_qualified_type().minor_subtype());
}

t_town_type t_editor_town::get_type() const
{
	return t_town_type(get_model().get_qualified_type().major_subtype());
}

// Before version 4 the state came at once, with the version of the town, and the town had no
// spells of its own.
VA(0x005b9b10, 0x250)
bool t_editor_town::read(std::streambuf& stream)
{
	t_spell_set required_spells;
	t_spell_set potential_spells;
	int         version;

	try
	{
		version = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (version < 0 || version > k_town_version)
		return false;

	t_state state;

	if (version >= k_town_map_version_with_spells)
	{
		if (!::read(stream, required_spells) || !::read(stream, potential_spells) || !state.read(stream))
			return false;
	}
	else
	{
		potential_spells.set();
		if (!state.read(stream, version))
			return false;
	}
	swap(state);
	m_required_spells = required_spells;
	m_potential_spells = potential_spells;
	return true;
}

VA(0x005b9d60, 0xda)
bool t_editor_town::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_town_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return ::write(stream, m_required_spells) && ::write(stream, m_potential_spells) && t_editor_town_base::write(stream);
}

VA(0x005b9e40, 0x24)
void t_editor_random_town::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_town_base::accept(visitor);
}

VA(0x005b9e70, 0x24)
void t_editor_random_town::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_town_base::accept(visitor);
}

VA(0x005b9ea0, 0x104)
std::auto_ptr<t_abstract_adv_object> t_editor_random_town::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_town(*this));
}

void t_editor_random_town::get_alignments(t_alignment_set& result) const
{
	result.set();
}

t_two_way_facing t_editor_random_town::get_facing() const
{
	return t_two_way_facing(get_model().get_qualified_type().major_subtype());
}

VA(0x005ba000, 0x1f)
std::string t_editor_random_town::get_linked_object_name() const
{
	return get_name();
}

VA(0x005ba020, 0x264)
bool t_editor_random_town::read(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (version < 0 || version > k_random_town_version)
		return false;

	t_state state;

	if (version >= k_random_town_map_version_with_link)
	{
		if (!t_editor_linked_object_no_town::read(stream) || !state.read(stream))
			return false;
	}
	else
	{
		t_editor_linked_object_no_town::reset();
		if (!state.read(stream, version))
			return false;
	}
	swap(state);
	return true;
}

VA(0x005ba290, 0xcb)
bool t_editor_random_town::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_random_town_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_editor_linked_object_no_town::write(stream) && t_editor_town_base::write(stream);
}
