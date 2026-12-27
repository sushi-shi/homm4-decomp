// A scroll or a parchment that lies on the editor's map: an artifact with a spell of its own.
#ifndef EDITOR_ADV_SPELL_ARTIFACT_H
#define EDITOR_ADV_SPELL_ARTIFACT_H

#include "editor_adv_artifact.h"
#include "spell.h"

class t_editor_adv_spell_artifact : public t_editor_adv_artifact
{
public:
	t_editor_adv_spell_artifact(std::string const& model_name)
		: t_editor_adv_artifact(model_name), m_spell(k_spell_bless)
	{
	}
	t_editor_adv_spell_artifact(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_adv_artifact(model), m_spell(k_spell_bless)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual std::string                          get_name() const; // with that of the spell
	t_spell                                      get_spell() const
	{
		return m_spell;
	}
	virtual bool read(std::streambuf& stream);
	void         set_spell(t_spell spell)
	{
		m_spell = spell;
	}
	virtual bool write(std::streambuf& stream) const;

private:
	t_spell m_spell;
}; // SIZE(t_editor_adv_spell_artifact, 0x1c)

#endif
