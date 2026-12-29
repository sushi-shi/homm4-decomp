#include "precompiled.h"

#include "editor_prison.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_prison> const k_registration(k_adv_object_prison);
}

void t_editor_prison::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_prison::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_prison::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_prison(*this));
}

void t_editor_prison::enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const
{
	std::string const& name = m_hero.get_name();

	if (!name.empty())
		client.receive(name);
}

void t_editor_prison::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	m_hero.export_text(stream);
}

bool t_editor_prison::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || m_hero.has_text();
}

void t_editor_prison::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		m_hero.import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_prison, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

bool t_editor_prison::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		if (!m_hero.read(stream))
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_prison::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		if (!m_hero.write(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
