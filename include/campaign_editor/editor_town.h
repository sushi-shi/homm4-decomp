// The towns of the editor's map: one of a kind that the author chooses, and one whose kind the game
// chooses.
//
// Evidence: the type information has the classes and t_editor_town_base::t_state::t_read_failure.
// The members are named after those of the game's t_abstract_town and t_town, whose
// read_from_map reads the same parts in the same order.
#ifndef EDITOR_TOWN_H
#define EDITOR_TOWN_H

#include <bitset>
#include <memory>
#include <string>
#include <vector>

#include "ai_importance.h"
#include "copy_on_write_ptr.h"
#include "editor_army_troops.h"
#include "editor_hero_holder.h"
#include "editor_linked_object.h"
#include "editor_ownable_adv_object.h"
#include "editor_ownable_event.h"
#include "editor_scriptable_object.h"
#include "editor_stationary_adv_object.h"
#include "owned_ptr.h"
#include "script_context_type.h"
#include "skill_set.h"
#include "spell.h"
#include "static_vector.h"
#include "town_building.h"
#include "two_way_facing.h"

class t_editor_town_base : public t_editor_stationary_adv_object, public t_editor_playable_adv_object,
                           public t_editor_scriptable_object, public t_editor_hero_holder
{
public:
	enum t_building_state
	{
		k_building_not_built,
		k_building_built,
		k_building_disabled // the town can never have it
	};

	// The numbers of t_town_scriptable_event in the game's abstract_town.h.
	enum
	{
		k_town_event_begin_combat,
		k_town_event_lose_combat,
		k_town_event_win_combat,
		k_town_event_entered,

		k_town_scriptable_event_count
	};

	typedef t_static_vector<t_building_state, k_town_building_count>                            t_building_states;
	typedef t_static_vector<t_editor_ownable_built_in_event, k_town_scriptable_event_count>     t_built_in_event_vector;
	typedef std::vector<t_editor_ownable_continuous_event>                                      t_continuous_event_vector;
	typedef std::vector<t_editor_ownable_timed_event>                                           t_timed_event_vector;
	typedef std::vector<t_editor_ownable_triggerable_event>                                     t_triggerable_event_vector;

	t_editor_town_base(t_editor_town_base const& other);
	t_editor_town_base(std::string const& model_name);
	t_editor_town_base(t_resource_cache<t_adv_object_model> const& model);
	virtual ~t_editor_town_base();

	static t_script_context get_script_context(int event); // of a built-in one

	virtual void                           enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const;
	virtual void                           enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void                           enumerate_triggerable_event_names(
		t_editor_triggerable_event_name_enumeration_client& client) const;
	virtual void                           export_text(std::ostream& stream) const;
	t_ai_importance                        get_ai_importance() const;
	t_skill_set const&                     get_allowed_skills() const; // that its school may teach
	t_building_states const*               get_buildings() const;      // 0 for the usual ones
	t_editor_ownable_built_in_event const& get_built_in_event(int event) const;
	t_continuous_event_vector const&       get_continuous_events() const;
	virtual t_two_way_facing               get_facing() const = 0;
	bool                                   get_fort() const;       // whether one of the usual buildings is a fort
	t_editor_army_troops const*            get_garrison() const;   // 0 for the usual one
	std::string const&                     get_given_name() const; // empty if the game chooses the name
	virtual t_editor_adv_object&           get_object();
	virtual t_editor_adv_object const&     get_object() const;
	virtual t_player_color                 get_player_color() const;
	t_skill_set const&                     get_required_skills() const; // that its school must teach
	t_timed_event_vector const&            get_timed_events() const;
	t_triggerable_event_vector const&      get_triggerable_events() const;
	bool                                   has_custom_skills() const; // not whatever the game chooses
	virtual bool                           has_text() const;
	virtual void                           import_text(std::istream& stream);
	virtual bool                           read(std::streambuf& stream);
	void                                   set_ai_importance(t_ai_importance importance);
	void                                   set_allowed_skills(t_skill_set const& skills);
	void                                   set_buildings(std::auto_ptr<t_building_states> buildings);
	void                                   set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event);
	void                                   set_continuous_events(t_continuous_event_vector& events); // the vector is empty then
	void                                   set_custom_skills(bool custom_skills);
	void                                   set_fort(bool fort);
	void                                   set_garrison(std::auto_ptr<t_editor_army_troops> garrison);
	void                                   set_given_name(std::string const& name);
	virtual void                           set_owner(t_player_color owner);
	void                                   set_required_skills(t_skill_set const& skills);
	void                                   set_timed_events(t_timed_event_vector& events);             // the vector is empty then
	void                                   set_triggerable_events(t_triggerable_event_vector& events); // the vector is empty then
	virtual bool                           write(std::streambuf& stream) const;

protected:
	struct t_data;

	// What a map says of a town, before the town takes it.
	class t_state
	{
	public:
		class t_read_failure
		{
		};

		t_state()
		{
		}
		t_state(std::streambuf& stream)
		{
			if (!read(stream))
				throw t_read_failure();
		}

		bool read(std::streambuf& stream);
		bool read(std::streambuf& stream, int version);

		t_player_color              m_owner;
		t_copy_on_write_ptr<t_data> m_data;
	}; // SIZE(t_editor_town_base::t_state, 0x8)

	void swap(t_state& state);

private:
	t_copy_on_write_ptr<t_data> m_data;
}; // SIZE(t_editor_town_base, 0x30)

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

class t_editor_town : public t_editor_town_base
{
public:
	typedef std::bitset<k_spell_count> t_spell_set;

	t_editor_town(std::string const& model_name)
		: t_editor_town_base(model_name)
	{
		m_allowed_spells.set();
	}
	t_editor_town(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_town_base(model)
	{
		m_allowed_spells.set();
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // its own
	t_spell_set const&                           get_allowed_spells() const                     // that its mage guild may teach
	{
		return m_allowed_spells;
	}
	virtual t_two_way_facing get_facing() const;
	t_spell_set const&       get_required_spells() const // that its mage guild must teach
	{
		return m_required_spells;
	}
	t_town_type  get_type() const;
	virtual bool read(std::streambuf& stream);
	void         set_allowed_spells(t_spell_set const& spells)
	{
		m_allowed_spells = spells;
	}
	void set_required_spells(t_spell_set const& spells)
	{
		m_required_spells = spells;
	}
	virtual bool write(std::streambuf& stream) const;

private:
	t_spell_set m_required_spells;
	t_spell_set m_allowed_spells;
}; // SIZE(t_editor_town, 0x60)

class t_editor_random_town : public t_editor_town_base, public t_editor_linked_object_no_town
{
public:
	t_editor_random_town(std::string const& model_name)
		: t_editor_town_base(model_name)
	{
	}
	t_editor_random_town(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_town_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // all, as nobody knows yet
	virtual t_two_way_facing                     get_facing() const;
	virtual std::string                          get_linked_object_name() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_random_town, 0x3c)

#endif
