#include "stdafx.h"

#include "editor_gateway.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_gateway> const k_gateway_registration(k_adv_object_gateway);
	t_editor_adv_object_type_registration<t_editor_gateway> const k_entry_registration(k_adv_object_teleporter_entrance);
	t_editor_adv_object_type_registration<t_editor_gateway> const k_exit_registration(k_adv_object_teleporter_exit);
}

VA(0x00579950, 0x24)
void t_editor_gateway::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00579980, 0x24)
void t_editor_gateway::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005799b0, 0x132)
std::auto_ptr<t_abstract_adv_object> t_editor_gateway::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_gateway(*this));
}

VA(0x00579af0, 0x24)
void t_editor_gateway::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	if (!m_custom_name.empty())
		::export_text(stream, m_custom_name);
}

// Evidence: folded with the equal function of t_editor_sign at 0x005b55c0.
bool t_editor_gateway::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || !m_custom_name.empty();
}

// A gateway without a name has no line in the file.
VA(0x00579b20, 0xe2)
void t_editor_gateway::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		if (!m_custom_name.empty())
			::import_text(stream).swap(m_custom_name);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_gateway, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

// The name came with version 1.
VA(0x00579d80, 0x15f)
bool t_editor_gateway::read(std::streambuf& stream)
{
	std::string name;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1 && !read_string16(stream, name))
			throw t_streambuf_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_custom_name.swap(name);
	return true;
}

VA(0x00579ee0, 0xf2)
bool t_editor_gateway::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		if (!write_string16(stream, m_custom_name))
			throw t_streambuf_write_failure();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
