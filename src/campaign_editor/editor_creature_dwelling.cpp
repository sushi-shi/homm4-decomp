#include "editor_creature_dwelling.h"

#include "adv_object_model.h"
#include "creature_traits.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "map_version.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = k_dwelling_map_version_with_events;
	int const k_random_version = k_random_dwelling_map_version_with_events;

	t_editor_adv_object_type_registration<t_editor_creature_dwelling> const k_registration(k_adv_object_creature_dwelling);
	t_editor_adv_object_type_registration<t_editor_random_creature_dwelling> const k_random_dwelling_registration(k_adv_object_random_creature_dwelling);
}

t_editor_adv_object& t_editor_creature_dwelling_base::get_object()
{
	return t_editor_ownable_scriptable_stationary_adv_object::get_object();
}

t_editor_adv_object const& t_editor_creature_dwelling_base::get_object() const
{
	return t_editor_ownable_scriptable_stationary_adv_object::get_object();
}

t_player_color t_editor_creature_dwelling_base::get_owner() const
{
	return t_editor_ownable_scriptable_stationary_adv_object::get_owner();
}

void t_editor_creature_dwelling_base::set_owner(t_player_color owner)
{
	t_editor_ownable_scriptable_stationary_adv_object::set_owner(owner);
}

void t_editor_creature_dwelling::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_creature_dwelling_base::accept(visitor);
}

void t_editor_creature_dwelling::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_creature_dwelling_base::accept(visitor);
}

std::auto_ptr<t_abstract_adv_object> t_editor_creature_dwelling::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_creature_dwelling(*this));
}

t_creature_type t_editor_creature_dwelling::get_creature_type() const
{
	return t_creature_type(get_model().get_qualified_type().major_subtype());
}

void t_editor_creature_dwelling::get_alignments(t_alignment_set& result) const
{
	result.reset();
	result.set(get_traits(get_creature_type()).alignment);
}

// The owner came with version 1, the events with version 2.
//
// Retail bug: nobody catches t_state::t_read_failure here, as the lighthouse does. A map that ends
// in the events of a dwelling is not refused; the exception goes on to whoever loads the map.
//
// Ours, not proven: state_version as a separate local.
bool t_editor_creature_dwelling::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;

		t_player_color owner;

		if (version >= 1)
		{
			owner = t_player_color(get<unsigned char>(stream));
			if (owner < 0 || owner >= k_player_color_count)
				return false;
		}
		else
			owner = k_player_gray;

		int const state_version = version >= k_dwelling_map_version_with_events ? 1 : 0;
		t_state   state(stream, state_version);

		set_owner(owner);
		swap(state);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_creature_dwelling::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, get_owner());
		if (!write_state(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

void t_editor_random_creature_dwelling::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_creature_dwelling_base::accept(visitor);
}

void t_editor_random_creature_dwelling::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_creature_dwelling_base::accept(visitor);
}

std::auto_ptr<t_abstract_adv_object> t_editor_random_creature_dwelling::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_random_creature_dwelling(*this));
}

void t_editor_random_creature_dwelling::export_text(std::ostream& stream) const
{
	t_editor_creature_dwelling_base::export_text(stream);
	t_editor_linked_object::export_text(stream);
}

std::string t_editor_random_creature_dwelling::get_linked_object_name() const
{
	return get_name();
}

void t_editor_random_creature_dwelling::get_alignments(t_alignment_set& result) const
{
	result.set();
}

bool t_editor_random_creature_dwelling::has_text() const
{
	return t_editor_creature_dwelling_base::has_text() || t_editor_linked_object::has_text();
}

void t_editor_random_creature_dwelling::import_text(std::istream& stream)
{
	try
	{
		t_editor_creature_dwelling_base::import_text(stream);
		t_editor_linked_object::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_random_creature_dwelling,
			t_typed_import_text_error<t_editor_ownable_scriptable_stationary_adv_object,
									  t_typed_import_text_error<t_editor_adv_object, t_import_text_error> > >();
	}
}

// The owner came with version 1, the link with version 2, the events with version 3. Nothing is
// read of a map of version 0. The error of the events goes on here, too.
//
// Ours, not proven: state_version as a separate local.
bool t_editor_random_creature_dwelling::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_random_version)
			return false;

		t_player_color owner;

		if (version >= 1)
		{
			owner = t_player_color(get<unsigned char>(stream));
			if (owner < 0 || owner >= k_player_color_count)
				return false;
		}
		else
			owner = k_player_gray;

		int const state_version = version >= k_random_dwelling_map_version_with_events ? 1 : 0;
		t_state   state(stream, state_version);

		set_owner(owner);
		swap(state);
		if (version >= k_random_dwelling_map_version_with_link)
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

bool t_editor_random_creature_dwelling::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_random_version);
		put<unsigned char>(stream, get_owner());
		if (!write_state(stream))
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
