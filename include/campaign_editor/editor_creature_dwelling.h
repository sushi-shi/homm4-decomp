// A dwelling of the editor's map, and the one whose creature the game chooses.
//
// Evidence: the names of the members are ours.
#ifndef EDITOR_CREATURE_DWELLING_H
#define EDITOR_CREATURE_DWELLING_H

#include "creature_type.h"
#include "editor_linked_object.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"

class t_editor_creature_dwelling_base : public t_editor_ownable_scriptable_stationary_adv_object,
											 public t_editor_abstract_playable_adv_object
{
public:
	t_editor_creature_dwelling_base(std::string const& model_name)
		: t_editor_ownable_scriptable_stationary_adv_object(model_name)
	{
	}
	t_editor_creature_dwelling_base(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_ownable_scriptable_stationary_adv_object(model)
	{
	}

	virtual t_editor_adv_object&       get_object();
	virtual t_editor_adv_object const& get_object() const;
	virtual t_player_color             get_owner() const;
	virtual void                       set_owner(t_player_color owner);
}; // SIZE(t_editor_creature_dwelling_base, 0x38)

class t_editor_creature_dwelling : public t_editor_creature_dwelling_base
{
public:
	t_editor_creature_dwelling(std::string const& model_name)
		: t_editor_creature_dwelling_base(model_name)
	{
	}
	t_editor_creature_dwelling(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_creature_dwelling_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // that of its creature
	t_creature_type                              get_creature_type() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_creature_dwelling, 0x38)

class t_editor_random_creature_dwelling : public t_editor_creature_dwelling_base, public t_editor_linked_object
{
public:
	t_editor_random_creature_dwelling(std::string const& model_name)
		: t_editor_creature_dwelling_base(model_name)
	{
	}
	t_editor_random_creature_dwelling(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_creature_dwelling_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // all, as nobody knows yet
	virtual std::string                          get_linked_object_name() const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_random_creature_dwelling, 0x54)

#endif
