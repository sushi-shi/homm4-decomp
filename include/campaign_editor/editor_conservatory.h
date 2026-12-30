// A building of the editor's map that offers spells, and the one whose alignment the game chooses.
//
// Evidence: the names of the members are ours, after the labels of the dialog that shows the two
// sets, required_spells_label and potential_spells_label.
#ifndef EDITOR_CONSERVATORY_H
#define EDITOR_CONSERVATORY_H

#include <bitset>

#include "editor_linked_object.h"
#include "editor_stationary_adv_object.h"
#include "spell.h"
#include "town_type.h"

class t_editor_conservatory_base : public t_editor_stationary_adv_object
{
public:
	typedef std::bitset<k_spell_count> t_spell_set;

	t_editor_conservatory_base(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
		m_potential_spells.set();
	}
	t_editor_conservatory_base(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
		m_potential_spells.set();
	}

	t_spell_set const& get_potential_spells() const
	{
		return m_potential_spells;
	}
	t_spell_set const& get_required_spells() const
	{
		return m_required_spells;
	}
	void set_potential_spells(t_spell_set const& spells)
	{
		m_potential_spells = spells;
	}
	void set_required_spells(t_spell_set const& spells)
	{
		m_required_spells = spells;
	}

private:
	t_spell_set m_required_spells;
	t_spell_set m_potential_spells;
}; // SIZE(t_editor_conservatory_base, 0x48)

class t_editor_conservatory : public t_editor_conservatory_base
{
public:
	t_editor_conservatory(std::string const& model_name)
		: t_editor_conservatory_base(model_name)
	{
	}
	t_editor_conservatory(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_conservatory_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	t_town_type                                  get_alignment() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_conservatory, 0x48)

class t_editor_random_conservatory : public t_editor_conservatory_base, public t_editor_linked_object
{
public:
	t_editor_random_conservatory(std::string const& model_name)
		: t_editor_conservatory_base(model_name)
	{
	}
	t_editor_random_conservatory(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_conservatory_base(model)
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
}; // SIZE(t_editor_random_conservatory, 0x64)

#endif
