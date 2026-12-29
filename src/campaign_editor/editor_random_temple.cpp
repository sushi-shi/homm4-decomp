#include "precompiled.h"

#include "editor_random_temple.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_random_temple> const k_registration(k_adv_object_random_temple);
}

void t_editor_random_temple::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_random_temple::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_random_temple::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_random_temple(*this));
}

void t_editor_random_temple::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	t_editor_linked_object::export_text(stream);
}

std::string t_editor_random_temple::get_linked_object_name() const
{
	return get_name();
}

bool t_editor_random_temple::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || t_editor_linked_object::has_text();
}

void t_editor_random_temple::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		t_editor_linked_object::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_temple, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// The link came with version 1.
bool t_editor_random_temple::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		if (!t_editor_linked_object::read(stream))
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_random_temple::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		if (!t_editor_linked_object::write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
