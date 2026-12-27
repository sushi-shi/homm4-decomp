// A shrine of the editor's map, and the one whose spells the game chooses.
//
// Evidence: the names of the members are ours.
#ifndef EDITOR_SHRINE_H
#define EDITOR_SHRINE_H

#include <bitset>

#include "editor_linked_object.h"
#include "editor_stationary_adv_object.h"
#include "spell.h"
#include "town_type.h"

class t_editor_shrine_base : public t_editor_stationary_adv_object
{
public:
	typedef std::bitset<k_spell_count> t_spell_set;

	t_editor_shrine_base(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_allowed_spells(~t_spell_set())
	{
	}
	t_editor_shrine_base(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_allowed_spells(~t_spell_set())
	{
	}

	t_spell_set const& get_allowed_spells() const
	{
		return m_allowed_spells;
	}
	int  get_spell_level() const;
	void set_allowed_spells(t_spell_set const& spells)
	{
		m_allowed_spells = spells;
	}

private:
	t_spell_set m_allowed_spells;
}; // SIZE(t_editor_shrine_base, 0x30)

class t_editor_shrine : public t_editor_shrine_base
{
public:
	t_editor_shrine(std::string const& model_name)
		: t_editor_shrine_base(model_name)
	{
	}
	t_editor_shrine(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_shrine_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	t_town_type                                  get_alignment() const;
	virtual std::string                          get_name() const; // with the level and the alignment of its spells
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_shrine, 0x30)

class t_editor_random_shrine : public t_editor_shrine_base, public t_editor_linked_object
{
public:
	t_editor_random_shrine(std::string const& model_name)
		: t_editor_shrine_base(model_name)
	{
	}
	t_editor_random_shrine(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_shrine_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual std::string                          get_linked_object_name() const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_random_shrine, 0x4c)

#endif
