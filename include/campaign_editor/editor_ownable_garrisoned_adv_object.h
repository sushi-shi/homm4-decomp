// A garrison or a mine of the editor's map that a player can own from the start.
#ifndef EDITOR_OWNABLE_GARRISONED_ADV_OBJECT_H
#define EDITOR_OWNABLE_GARRISONED_ADV_OBJECT_H

#include "editor_garrisoned_adv_object.h"
#include "editor_ownable_adv_object.h"

class t_editor_ownable_garrisoned_adv_object : public t_editor_garrisoned_adv_object, public t_editor_playable_adv_object
{
public:
	t_editor_ownable_garrisoned_adv_object(std::string const& model_name)
		: t_editor_garrisoned_adv_object(model_name), m_can_remove_garrison(true)
	{
	}
	t_editor_ownable_garrisoned_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_garrisoned_adv_object(model), m_can_remove_garrison(true)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	bool                                         can_remove_garrison() const // whether its owner may take it along
	{
		return m_can_remove_garrison;
	}
	virtual std::unique_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 get_alignments(t_alignment_set& result) const; // of the garrison
	virtual t_editor_adv_object&                 get_object();
	virtual t_editor_adv_object const&           get_object() const;
	virtual t_player_color                       get_player_color() const;
	virtual bool                                 is_playable() const; // with creatures that can leave
	virtual bool                                 read(std::streambuf& stream);
	void                                         set_can_remove_garrison(bool can_remove)
	{
		m_can_remove_garrison = can_remove;
	}
	virtual void set_owner(t_player_color owner);
	virtual bool write(std::streambuf& stream) const;

private:
	bool m_can_remove_garrison;
};

#endif
