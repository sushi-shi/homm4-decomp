#include "stdafx.h"

#include "editor_random_altar.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_random_altar> const k_registration(k_adv_object_random_teacher);
}

VA(0x00587d50, 0x24)
void t_editor_random_altar::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00587d80, 0x24)
void t_editor_random_altar::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00587db0, 0x154)
std::auto_ptr<t_abstract_adv_object> t_editor_random_altar::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_altar(*this));
}

VA(0x00587fd0, 0x1c)
void t_editor_random_altar::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	t_editor_linked_object::export_text(stream);
}

// Evidence: folded with that of t_editor_random_temple.
std::string t_editor_random_altar::get_linked_object_name() const
{
	return get_name();
}

VA(0x00587ff0, 0x23)
bool t_editor_random_altar::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || t_editor_linked_object::has_text();
}

VA(0x00588020, 0xb6)
void t_editor_random_altar::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		t_editor_linked_object::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_altar, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// The skills and the link came with version 1.
VA(0x00588250, 0x1fa)
bool t_editor_random_altar::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		m_allowed_skills = get_bitset<k_primary_skill_count>(stream);
		if (!t_editor_linked_object::read(stream))
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00588450, 0x117)
bool t_editor_random_altar::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put_bitset(stream, m_allowed_skills);
		if (!t_editor_linked_object::write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
