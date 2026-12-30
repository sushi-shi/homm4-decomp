// A prison of the editor's map with the hero in it.
//
// Evidence: the type information has the class and its bases.
#ifndef EDITOR_PRISON_H
#define EDITOR_PRISON_H

#include "editor_hero.h"
#include "editor_hero_holder.h"
#include "editor_stationary_adv_object.h"

class t_editor_prison : public t_editor_stationary_adv_object, public t_editor_hero_holder
{
public:
	t_editor_prison(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_hero(k_random_hero_class, k_gender_unknown)
	{
	}
	t_editor_prison(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_hero(k_random_hero_class, k_gender_unknown)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

	t_editor_hero& get_hero()
	{
		return m_hero;
	}
	t_editor_hero const& get_hero() const
	{
		return m_hero;
	}

private:
	t_editor_hero m_hero;
}; // SIZE(t_editor_prison, 0xd0)

#endif
