// An altar of the editor's map whose skill the game chooses out of those that the map allows, by
// the town or the player it is tied to.
#ifndef EDITOR_RANDOM_ALTAR_H
#define EDITOR_RANDOM_ALTAR_H

#include <bitset>

#include "editor_linked_object.h"
#include "editor_stationary_adv_object.h"
#include "skill_type.h"

class t_editor_random_altar : public t_editor_stationary_adv_object, public t_editor_linked_object
{
public:
	typedef std::bitset<k_primary_skill_count> t_skill_set;

	t_editor_random_altar(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_allowed_skills(~t_skill_set())
	{
	}
	t_editor_random_altar(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_allowed_skills(~t_skill_set())
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual std::string                          get_linked_object_name() const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	t_skill_set const&                           get_allowed_skills() const
	{
		return m_allowed_skills;
	}
	bool is_skill_allowed(t_skill_type skill) const
	{
		return m_allowed_skills.test(skill);
	}
	void set_allowed_skills(t_skill_set const& skills)
	{
		m_allowed_skills = skills;
	}
	void set_skill_allowed(t_skill_type skill, bool is_allowed)
	{
		m_allowed_skills.set(skill, is_allowed);
	}
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

private:
	t_skill_set m_allowed_skills;
}; // SIZE(t_editor_random_altar, 0x38)

#endif
