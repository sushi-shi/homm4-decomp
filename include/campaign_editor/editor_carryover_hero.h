// The place on the editor's map where a hero of the map before comes in.
//
// Evidence: the names of the members are ours, after t_carryover_hero of the game, which reads what
// write() writes.
#ifndef EDITOR_CARRYOVER_HERO_H
#define EDITOR_CARRYOVER_HERO_H

#include <string>

#include "editor_abstract_scriptable_hero.h"
#include "editor_hero_holder.h"
#include "editor_ownable_adv_object.h"
#include "editor_patroller.h"
#include "editor_stationary_adv_object.h"
#include "owned_ptr.h"

class t_editor_carryover_hero : public t_editor_stationary_adv_object,
								public t_editor_playable_adv_object,
								public t_editor_hero_holder,
								public t_editor_abstract_scriptable_hero,
								public t_editor_patroller
{
public:
	t_editor_carryover_hero(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_carryover_hero(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}
	t_editor_carryover_hero(t_editor_carryover_hero const& other);

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // all: the hero is not known
	virtual t_editor_hero_events&                get_events();
	virtual t_editor_hero_events const&          get_events() const;
	std::string const&                           get_hero_name() const // empty for the most powerful hero that is left
	{
		return m_hero_name;
	}
	virtual t_editor_adv_object&                get_object();
	virtual t_editor_adv_object const&          get_object() const;
	virtual t_editor_patrol_info const*         get_patrol_info() const;
	virtual t_player_color                      get_player_color() const;
	virtual bool                                has_text() const;
	virtual void                                import_text(std::istream& stream);
	virtual bool                                read(std::streambuf& stream);
	virtual std::auto_ptr<t_editor_patrol_info> release_patrol_info();
	void                                        set_hero_name(std::string const& name)
	{
		m_hero_name = name;
	}
	virtual void set_owner(t_player_color owner);
	virtual void set_patrol_info(std::auto_ptr<t_editor_patrol_info> info);
	virtual bool write(std::streambuf& stream) const;

private:
	std::string                       m_hero_name;
	t_editor_hero_events              m_events;
	t_owned_ptr<t_editor_patrol_info> m_patrol_info;
}; // SIZE(t_editor_carryover_hero, 0x48)

#endif
