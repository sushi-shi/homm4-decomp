#include "precompiled.h"

#include "editor_school_of_magic.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_magic_university> const k_magic_university_registration(k_adv_object_school, 0);
	t_editor_adv_object_type_registration<t_editor_war_college> const k_war_college_registration(k_adv_object_school, 1);
	t_editor_adv_object_type_registration<t_editor_school_of_magic> const k_school_of_magic_registration(k_adv_object_school, 2);
	t_editor_adv_object_type_registration<t_editor_school_of_war> const k_school_of_war_registration(k_adv_object_school, 3);
	t_editor_adv_object_type_registration<t_editor_library> const k_library_registration(k_adv_object_school, 4);
	t_editor_adv_object_type_registration<t_editor_war_institute> const k_war_institute_registration(k_adv_object_school, 5);
	t_editor_adv_object_type_registration<t_editor_witchs_hut> const k_witchs_hut_registration(k_adv_object_school, 6);
	t_editor_adv_object_type_registration<t_editor_beastmasters_hut> const k_beastmasters_hut_registration(k_adv_object_school, 7);
}

// The skills came with version 1.
//
// Retail bug: nobody looks whether the skills could be read or written.
bool t_editor_school_base::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		if (version >= 1)
		{
			m_allowed_skills.read(stream);
			m_preferred_skills.read(stream);
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_school_base::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		m_allowed_skills.write(stream);
		m_preferred_skills.write(stream);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

void t_editor_magic_university::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_magic_university::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_magic_university::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_magic_university(*this));
}

i32 t_editor_magic_university::get_maximum_preferred_skills() const
{
	return 4;
}

i32 t_editor_magic_university::get_minimum_allowed_skills() const
{
	return 4;
}

t_skill_set const& t_editor_magic_university::get_default_available_skill_set() const
{
	return get_skill_set(false, true, true, false);
}

void t_editor_war_college::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_war_college::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_war_college::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_war_college(*this));
}

i32 t_editor_war_college::get_maximum_preferred_skills() const
{
	return 4;
}

i32 t_editor_war_college::get_minimum_allowed_skills() const
{
	return 4;
}

t_skill_set const& t_editor_war_college::get_default_available_skill_set() const
{
	return get_skill_set(false, true, false, true);
}

void t_editor_school_of_magic::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_school_of_magic::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_school_of_magic::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_school_of_magic(*this));
}

i32 t_editor_school_of_magic::get_maximum_preferred_skills() const
{
	return 2;
}

i32 t_editor_school_of_magic::get_minimum_allowed_skills() const
{
	return 2;
}

t_skill_set const& t_editor_school_of_magic::get_default_available_skill_set() const
{
	return get_skill_set(true, false, true, false);
}

void t_editor_school_of_war::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_school_of_war::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_school_of_war::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_school_of_war(*this));
}

i32 t_editor_school_of_war::get_maximum_preferred_skills() const
{
	return 2;
}

i32 t_editor_school_of_war::get_minimum_allowed_skills() const
{
	return 2;
}

t_skill_set const& t_editor_school_of_war::get_default_available_skill_set() const
{
	return get_skill_set(true, false, false, true);
}

void t_editor_library::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_library::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_library::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_library(*this));
}

i32 t_editor_library::get_maximum_preferred_skills() const
{
	return k_skill_type_count;
}

i32 t_editor_library::get_minimum_allowed_skills() const
{
	return 1;
}

t_skill_set const& t_editor_library::get_default_available_skill_set() const
{
	return get_skill_set(true, true, true, false);
}

void t_editor_war_institute::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_war_institute::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_war_institute::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_war_institute(*this));
}

i32 t_editor_war_institute::get_maximum_preferred_skills() const
{
	return k_skill_type_count;
}

i32 t_editor_war_institute::get_minimum_allowed_skills() const
{
	return 1;
}

t_skill_set const& t_editor_war_institute::get_default_available_skill_set() const
{
	return get_skill_set(true, true, false, true);
}

void t_editor_witchs_hut::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_witchs_hut::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_witchs_hut::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_witchs_hut(*this));
}

i32 t_editor_witchs_hut::get_maximum_preferred_skills() const
{
	return 1;
}

i32 t_editor_witchs_hut::get_minimum_allowed_skills() const
{
	return 1;
}

t_skill_set const& t_editor_witchs_hut::get_default_available_skill_set() const
{
	return get_skill_set(true, false, true, false);
}

void t_editor_beastmasters_hut::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_beastmasters_hut::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_beastmasters_hut::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_beastmasters_hut(*this));
}

i32 t_editor_beastmasters_hut::get_maximum_preferred_skills() const
{
	return 1;
}

i32 t_editor_beastmasters_hut::get_minimum_allowed_skills() const
{
	return 1;
}

t_skill_set const& t_editor_beastmasters_hut::get_default_available_skill_set() const
{
	return get_skill_set(true, false, false, true);
}
