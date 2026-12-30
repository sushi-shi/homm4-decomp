#include "fixed_ints.h"
#include "editor_sign.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_sign> const k_sign_registration(k_adv_object_sign);
	t_editor_adv_object_type_registration<t_editor_sign> const k_bottle_registration(k_adv_object_ocean_bottle);
}

void t_editor_sign::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_sign::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_sign::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_sign(*this));
}

void t_editor_sign::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	if (!m_text.empty())
		::export_text(stream, m_text);
}

bool t_editor_sign::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || !m_text.empty();
}

void t_editor_sign::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		if (!m_text.empty())
			::import_text(stream).swap(m_text);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_sign, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// Version 1 added the text.
//
// Retail bug: a short read leaves the previous text intact. The sign still
// reports success because it ignores the return value of read_string16.
bool t_editor_sign::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		read_string16(stream, m_text);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

// Retail bug: the sign reports success even if write_string16 returns false.
bool t_editor_sign::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		write_string16(stream, m_text);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
