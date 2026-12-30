#include "stdafx.h"

#include "editor_conservatory.h"

#include "adv_object_model.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = 1;
	int const k_random_version = 2;

	t_editor_adv_object_type_registration<t_editor_conservatory> const k_conservatory_registration(k_adv_object_conservatory);
	t_editor_adv_object_type_registration<t_editor_random_conservatory> const k_random_registration(k_adv_object_random_conservatory);
}

VA(0x005726d0, 0x24)
void t_editor_conservatory::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00572700, 0x24)
void t_editor_conservatory::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00572730, 0x136)
std::auto_ptr<t_abstract_adv_object> t_editor_conservatory::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_conservatory(*this));
}

// Evidence: folded with the equal function of t_editor_random_town at 0x00574890.
t_town_type t_editor_conservatory::get_alignment() const
{
	return t_town_type(get_model().get_qualified_type().major_subtype());
}

// Version 1 added the spells. A failed spell read throws t_streambuf_read_failure.
VA(0x00572870, 0x100)
bool t_editor_conservatory::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;

		t_spell_set potential_spells;
		t_spell_set required_spells;

		::read(stream, potential_spells);
		::read(stream, required_spells);
		set_potential_spells(potential_spells);
		set_required_spells(required_spells);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00572970, 0xae)
bool t_editor_conservatory::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		if (!::write(stream, get_potential_spells()))
			return false;
		if (!::write(stream, get_required_spells()))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00572a20, 0x24)
void t_editor_random_conservatory::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00572a50, 0x24)
void t_editor_random_conservatory::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00572a80, 0x144)
std::auto_ptr<t_abstract_adv_object> t_editor_random_conservatory::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_conservatory(*this));
}

VA(0x00572e40, 0x1c)
void t_editor_random_conservatory::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	t_editor_linked_object::export_text(stream);
}

VA(0x00572e60, 0x1f)
std::string t_editor_random_conservatory::get_linked_object_name() const
{
	return get_name();
}

VA(0x00572e80, 0x23)
bool t_editor_random_conservatory::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || t_editor_linked_object::has_text();
}

VA(0x00572eb0, 0xb6)
void t_editor_random_conservatory::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		t_editor_linked_object::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_conservatory, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// Version 1 added the link. Version 2 puts the spells before it.
//
// Evidence: the reader subtracts 2 before it skips both lists, so version 2 is a case that runs on
// into the link. An if compares.
VA(0x005730e0, 0x11d)
bool t_editor_random_conservatory::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_random_version)
			return false;
		switch (version)
		{
		case 2:
		{
			t_spell_set potential_spells;
			t_spell_set required_spells;

			::read(stream, potential_spells);
			::read(stream, required_spells);
			set_potential_spells(potential_spells);
			set_required_spells(required_spells);
		}
		// fall through
		default:
			if (!t_editor_linked_object::read(stream))
				return false;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00573200, 0xbb)
bool t_editor_random_conservatory::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_random_version);
		if (!::write(stream, get_potential_spells()))
			return false;
		if (!::write(stream, get_required_spells()))
			return false;
		if (!t_editor_linked_object::write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
