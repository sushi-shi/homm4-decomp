#include "stdafx.h"

#include "editor_shrine.h"

#include "adv_object_model.h"
#include "adv_object_strings.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "format_string.h"
#include "map_version.h"
#include "replace_keywords.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "town_properties.h"

namespace
{
	int const k_version = k_shrine_map_version_with_spell_set_version;
	int const k_random_version = k_random_shrine_map_version_with_link;

	t_editor_adv_object_type_registration<t_editor_shrine> const k_shrine_of_magic_registration(k_adv_object_shrine);
	t_editor_adv_object_type_registration<t_editor_random_shrine> const k_random_registration(k_adv_object_random_shrine);
}

VA(0x005b3c40, 0xd)
int t_editor_shrine_base::get_spell_level() const
{
	return get_model().get_qualified_type().major_subtype() + 1;
}

VA(0x005b3c50, 0x21)
void t_editor_shrine::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005b3c80, 0x21)
void t_editor_shrine::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005b3cb0, 0x133)
std::auto_ptr<t_abstract_adv_object> t_editor_shrine::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_shrine(*this));
}

VA(0x005b3df0, 0xc)
t_town_type t_editor_shrine::get_alignment() const
{
	return t_town_type(get_model().get_qualified_type().minor_subtype());
}

// Retail bug: if the type has no name, the shrine fetches the model name
// and discards it. The substitutions still use the empty string.
VA(0x005b3e00, 0x2d5)
std::string t_editor_shrine::get_name() const
{
	t_adv_object_model const& model = get_model();
	std::string               name;

	::get_name(model.get_qualified_type()).swap(name);
	if (name.empty())
		get_model_name();

	std::string level;

	format_string("%i", get_spell_level()).swap(level);
	replace_keywords(name, "%spell_level", level).swap(name);
	replace_keywords(name, "%magic_type", get_alignment_name(get_alignment())).swap(name);
	return name;
}

// Version 1 stores the original spell set. Version 2 prefixes the set with its
// own version. A short set throws t_streambuf_read_failure or t_streambuf_write_failure.
VA(0x005b40e0, 0xec)
bool t_editor_shrine::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;

		t_spell_set allowed_spells;

		if (version >= k_shrine_map_version_with_spell_set_version)
			::read(stream, allowed_spells);
		else
			read_version(stream, allowed_spells, 0);
		set_allowed_spells(allowed_spells);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b41d0, 0x9d)
bool t_editor_shrine::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		::write(stream, get_allowed_spells());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b4270, 0x24)
void t_editor_random_shrine::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005b42a0, 0x24)
void t_editor_random_shrine::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005b42d0, 0x137)
std::auto_ptr<t_abstract_adv_object> t_editor_random_shrine::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_shrine(*this));
}

VA(0x005b4520, 0x1c)
void t_editor_random_shrine::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	t_editor_linked_object::export_text(stream);
}

// Evidence: folded with that of t_editor_random_conservatory.
std::string t_editor_random_shrine::get_linked_object_name() const
{
	return get_name();
}

VA(0x005b4540, 0x23)
bool t_editor_random_shrine::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || t_editor_linked_object::has_text();
}

VA(0x005b4570, 0xb6)
void t_editor_random_shrine::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		t_editor_linked_object::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_shrine, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// The random shrine uses the same two spell formats. Version 3 adds the link.
VA(0x005b47a0, 0x243)
bool t_editor_random_shrine::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_random_version)
			return false;

		t_spell_set allowed_spells;

		if (version >= k_shrine_map_version_with_spell_set_version)
			::read(stream, allowed_spells);
		else
			read_version(stream, allowed_spells, 0);
		set_allowed_spells(allowed_spells);
		if (version >= k_random_shrine_map_version_with_link)
		{
			if (!t_editor_linked_object::read(stream))
				return false;
		}
		else
			t_editor_linked_object::reset();
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b49f0, 0xae)
bool t_editor_random_shrine::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_random_version);
		if (!::write(stream, get_allowed_spells()) || !t_editor_linked_object::write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
