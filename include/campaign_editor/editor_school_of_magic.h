// The eight places of the editor's map where a hero learns skills.
//
// Evidence: the names of the members are ours, those of the skills after the school of the game.
#ifndef EDITOR_SCHOOL_OF_MAGIC_H
#define EDITOR_SCHOOL_OF_MAGIC_H

#include "editor_stationary_adv_object.h"
#include "skill_set.h"

class t_editor_school_base : public t_editor_stationary_adv_object
{
public:
	t_editor_school_base(std::string const& model_name, t_skill_set const& allowed_skills)
		: t_editor_stationary_adv_object(model_name), m_allowed_skills(allowed_skills)
	{
	}
	t_editor_school_base(t_resource_cache<t_adv_object_model> const& model, t_skill_set const& allowed_skills)
		: t_editor_stationary_adv_object(model), m_allowed_skills(allowed_skills)
	{
	}

	virtual bool read(std::streambuf& stream);
	virtual bool write(std::streambuf& stream) const;

	// How many skills the dialog lets the maker of the map prefer at most, how many must stay
	// allowed, and out of which.
	virtual int                get_maximum_preferred_skills() const = 0;
	virtual int                get_minimum_allowed_skills() const = 0;
	virtual t_skill_set const& get_default_available_skill_set() const = 0;

	t_skill_set const& get_allowed_skills() const
	{
		return m_allowed_skills;
	}
	t_skill_set const& get_preferred_skills() const
	{
		return m_preferred_skills;
	}
	void set_allowed_skills(t_skill_set const& skills)
	{
		m_allowed_skills = skills;
	}
	void set_preferred_skills(t_skill_set const& skills)
	{
		m_preferred_skills = skills;
	}

private:
	t_skill_set m_allowed_skills;
	t_skill_set m_preferred_skills;
}; // SIZE(t_editor_school_base, 0x28)

class t_editor_magic_university : public t_editor_school_base
{
public:
	t_editor_magic_university(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(false, true, true, false))
	{
	}
	t_editor_magic_university(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(false, true, true, false))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_magic_university, 0x28)

class t_editor_war_college : public t_editor_school_base
{
public:
	t_editor_war_college(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(false, true, false, true))
	{
	}
	t_editor_war_college(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(false, true, false, true))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_war_college, 0x28)

class t_editor_school_of_magic : public t_editor_school_base
{
public:
	t_editor_school_of_magic(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, false, true, false))
	{
	}
	t_editor_school_of_magic(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, false, true, false))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_school_of_magic, 0x28)

class t_editor_school_of_war : public t_editor_school_base
{
public:
	t_editor_school_of_war(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, false, false, true))
	{
	}
	t_editor_school_of_war(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, false, false, true))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_school_of_war, 0x28)

class t_editor_library : public t_editor_school_base
{
public:
	t_editor_library(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, true, true, false))
	{
	}
	t_editor_library(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, true, true, false))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_library, 0x28)

class t_editor_war_institute : public t_editor_school_base
{
public:
	t_editor_war_institute(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, true, false, true))
	{
	}
	t_editor_war_institute(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, true, false, true))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_war_institute, 0x28)

class t_editor_witchs_hut : public t_editor_school_base
{
public:
	t_editor_witchs_hut(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, false, true, false))
	{
	}
	t_editor_witchs_hut(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, false, true, false))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_witchs_hut, 0x28)

class t_editor_beastmasters_hut : public t_editor_school_base
{
public:
	t_editor_beastmasters_hut(std::string const& model_name)
		: t_editor_school_base(model_name, get_skill_set(true, false, false, true))
	{
	}
	t_editor_beastmasters_hut(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_school_base(model, get_skill_set(true, false, false, true))
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_skill_set const&                   get_default_available_skill_set() const;
	virtual int                                  get_maximum_preferred_skills() const;
	virtual int                                  get_minimum_allowed_skills() const;
}; // SIZE(t_editor_beastmasters_hut, 0x28)

#endif
