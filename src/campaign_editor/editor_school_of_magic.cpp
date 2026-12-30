#include "va.h"

#include "editor_school_of_magic.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "school_subtype.h"
#include "streambuf_operators.h"

// Evidence: LINK folded the equal functions of the eight classes into one each; those without an
// address stand with the last of the class that has it.
namespace
{
	int const k_version = 1;

	// The university and college offer four secondary skills. The two schools teach
	// two primary skills. A hut teaches one.
	int const k_university_skill_count = 4;
	int const k_school_skill_count = 2;
	int const k_hut_skill_count = 1;
	// A library or an institute of war improves one skill of a hero. The name is ours.
	int const k_institute_skill_count = 1;

	t_editor_adv_object_type_registration<t_editor_magic_university> const k_university_of_magic_registration(
		k_adv_object_school, k_magic_university_subtype);
	t_editor_adv_object_type_registration<t_editor_war_college> const k_war_college_registration(
		k_adv_object_school, k_war_college_subtype);
	t_editor_adv_object_type_registration<t_editor_school_of_magic> const k_school_of_magic_registration(
		k_adv_object_school, k_school_of_magic_subtype);
	t_editor_adv_object_type_registration<t_editor_school_of_war> const k_war_school_registration(
		k_adv_object_school, k_school_of_war_subtype);
	t_editor_adv_object_type_registration<t_editor_library> const k_library_registration(
		k_adv_object_school, k_library_subtype);
	t_editor_adv_object_type_registration<t_editor_war_institute> const k_military_institute_registration(
		k_adv_object_school, k_war_institute_subtype);
	t_editor_adv_object_type_registration<t_editor_witchs_hut> const k_witch_hut_registration(
		k_adv_object_school, k_witch_hut_subtype);
	t_editor_adv_object_type_registration<t_editor_beastmasters_hut> const k_beastmasters_hut_registration(
		k_adv_object_school, k_beastmaster_hut_subtype);
}

// Version 1 added the allowed and preferred skill sets.
//
// Retail bug: an unsupported skill set version returns false without consuming
// the set. The school continues reading as if both sets were valid.
VA(0x00595b50, 0xc8)
bool t_editor_school_base::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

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

VA(0x00595c20, 0xa5)
bool t_editor_school_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		m_allowed_skills.write(stream);
		m_preferred_skills.write(stream);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00595cd0, 0x24)
void t_editor_magic_university::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00595d00, 0x24)
void t_editor_magic_university::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00595d30, 0x13e)
std::auto_ptr<t_abstract_adv_object> t_editor_magic_university::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_magic_university(*this));
}

int t_editor_magic_university::get_maximum_preferred_skills() const
{
	return k_university_skill_count;
}

int t_editor_magic_university::get_minimum_allowed_skills() const
{
	return k_university_skill_count;
}

VA(0x00595e70, 0xe)
t_skill_set const& t_editor_magic_university::get_default_available_skill_set() const
{
	return get_skill_set(false, true, true, false);
}

VA(0x00595e80, 0x21)
void t_editor_war_college::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00595eb0, 0x21)
void t_editor_war_college::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00595ee0, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_war_college::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_war_college(*this));
}

int t_editor_war_college::get_maximum_preferred_skills() const
{
	return k_university_skill_count;
}

VA(0x00596020, 0x6)
int t_editor_war_college::get_minimum_allowed_skills() const
{
	return k_university_skill_count;
}

VA(0x00596030, 0xe)
t_skill_set const& t_editor_war_college::get_default_available_skill_set() const
{
	return get_skill_set(false, true, false, true);
}

VA(0x00596040, 0x21)
void t_editor_school_of_magic::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596070, 0x21)
void t_editor_school_of_magic::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005960a0, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_school_of_magic::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_school_of_magic(*this));
}

int t_editor_school_of_magic::get_maximum_preferred_skills() const
{
	return k_school_skill_count;
}

int t_editor_school_of_magic::get_minimum_allowed_skills() const
{
	return k_school_skill_count;
}

t_skill_set const& t_editor_school_of_magic::get_default_available_skill_set() const
{
	return get_skill_set(true, false, true, false);
}

VA(0x005961e0, 0x21)
void t_editor_school_of_war::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596210, 0x21)
void t_editor_school_of_war::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596240, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_school_of_war::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_school_of_war(*this));
}

int t_editor_school_of_war::get_maximum_preferred_skills() const
{
	return k_school_skill_count;
}

int t_editor_school_of_war::get_minimum_allowed_skills() const
{
	return k_school_skill_count;
}

t_skill_set const& t_editor_school_of_war::get_default_available_skill_set() const
{
	return get_skill_set(true, false, false, true);
}

VA(0x00596380, 0x24)
void t_editor_library::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005963b0, 0x24)
void t_editor_library::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005963e0, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_library::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_library(*this));
}

int t_editor_library::get_maximum_preferred_skills() const
{
	return k_skill_type_count;
}

int t_editor_library::get_minimum_allowed_skills() const
{
	return k_institute_skill_count;
}

VA(0x00596520, 0xe)
t_skill_set const& t_editor_library::get_default_available_skill_set() const
{
	return get_skill_set(true, true, true, false);
}

VA(0x00596530, 0x21)
void t_editor_war_institute::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596560, 0x21)
void t_editor_war_institute::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596590, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_war_institute::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_war_institute(*this));
}

VA(0x005966d0, 0x6)
int t_editor_war_institute::get_maximum_preferred_skills() const
{
	return k_skill_type_count;
}

int t_editor_war_institute::get_minimum_allowed_skills() const
{
	return k_institute_skill_count;
}

VA(0x005966e0, 0xe)
t_skill_set const& t_editor_war_institute::get_default_available_skill_set() const
{
	return get_skill_set(true, true, false, true);
}

VA(0x005966f0, 0x21)
void t_editor_witchs_hut::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596720, 0x20)
void t_editor_witchs_hut::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00596740, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_witchs_hut::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_witchs_hut(*this));
}

int t_editor_witchs_hut::get_maximum_preferred_skills() const
{
	return k_hut_skill_count;
}

int t_editor_witchs_hut::get_minimum_allowed_skills() const
{
	return k_hut_skill_count;
}

VA(0x00596880, 0xe)
t_skill_set const& t_editor_witchs_hut::get_default_available_skill_set() const
{
	return get_skill_set(true, false, true, false);
}

VA(0x00596890, 0x24)
void t_editor_beastmasters_hut::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005968c0, 0x24)
void t_editor_beastmasters_hut::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005968f0, 0x139)
std::auto_ptr<t_abstract_adv_object> t_editor_beastmasters_hut::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_beastmasters_hut(*this));
}

int t_editor_beastmasters_hut::get_maximum_preferred_skills() const
{
	return k_hut_skill_count;
}

int t_editor_beastmasters_hut::get_minimum_allowed_skills() const
{
	return k_hut_skill_count;
}

VA(0x00596a30, 0xe)
t_skill_set const& t_editor_beastmasters_hut::get_default_available_skill_set() const
{
	return get_skill_set(true, false, false, true);
}
