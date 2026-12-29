// The armies of the editor's map: up to seven stacks of creatures and heroes, which can stand on a
// ship, belong to a player, patrol and have scripts.
//
// Evidence: the type information has t_editor_army, its bases and t_editor_army::t_impl::
// t_read_failure; the constructors make a t_impl of 0x4c bytes, which has all the data. The names
// of the members are ours, after t_army of the game, which reads what write() writes.
#ifndef EDITOR_ARMY_H
#define EDITOR_ARMY_H

#include <memory>

#include "ai_importance.h"
#include "editor_abstract_scriptable_army.h"
#include "editor_adv_actor.h"
#include "editor_hero_holder.h"
#include "editor_ownable_adv_object.h"
#include "editor_patroller.h"
#include "owned_ptr.h"
#include "town_type.h"

class t_editor_army_stack;
class t_editor_army_troops;

class t_editor_army : public t_editor_adv_actor,
					  public t_editor_playable_adv_object,
					  public t_editor_hero_holder,
					  public t_editor_abstract_scriptable_army,
					  public t_editor_patroller
{
public:
	t_editor_army(); // one stack of air elementals with the count left to the game
	t_editor_army(std::auto_ptr<t_editor_army_stack> stack);
	t_editor_army(t_town_type boat_type); // an empty ship
	t_editor_army(t_editor_army const& other);
	virtual ~t_editor_army();

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const;
	virtual void enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const;
	virtual void export_text(std::ostream& stream) const;
	virtual void get_alignments(t_alignment_set& result) const;
	virtual t_editor_army_events&               get_events();
	virtual t_editor_army_events const&         get_events() const;
	virtual t_adv_actor_model const&            get_model() const;
	virtual std::string                         get_name() const; // that of the model
	virtual t_editor_adv_object&                get_object();
	virtual t_editor_adv_object const&          get_object() const;
	virtual t_editor_patrol_info const*         get_patrol_info() const;
	virtual t_player_color                      get_player_color() const;
	virtual bool                                has_text() const;
	virtual void                                import_text(std::istream& stream);
	virtual bool                                is_playable() const;
	virtual bool                                read(std::streambuf& stream);
	virtual std::auto_ptr<t_editor_patrol_info> release_patrol_info();
	virtual void                                set_owner(t_player_color owner);
	virtual void                                set_patrol_info(std::auto_ptr<t_editor_patrol_info> info);
	virtual bool                                write(std::streambuf& stream) const;

	bool                        get_add_start_creatures() const; // those of the first two dwellings of its town
	t_ai_importance             get_ai_importance() const;
	t_town_type                 get_boat_type() const; // k_town_none on land
	t_editor_army_troops const& get_troops() const;
	void                        set_add_start_creatures(bool add_start_creatures);
	void                        set_ai_importance(t_ai_importance ai_importance);
	void                        set_boat_type(t_town_type boat_type);
	void                        set_troops(t_editor_army_troops& troops, t_town_type boat_type); // takes them out of `troops`

private:
	class t_impl;
	friend class t_impl;

	virtual void on_model_changed();

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_editor_army, 0x38)

#endif
