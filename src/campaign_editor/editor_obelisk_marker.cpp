#include "editor_obelisk_marker.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_obelisk_marker> const k_registration(k_adv_object_obelisk_marker);
}

void t_editor_obelisk_marker::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_obelisk_marker::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::auto_ptr<t_abstract_adv_object> t_editor_obelisk_marker::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_obelisk_marker(*this));
}

// The radius came with version 1.
bool t_editor_obelisk_marker::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
		{
			m_radius = 0;
			return true;
		}
		if (version < 0 || version > k_version)
			return false;
		m_radius = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_obelisk_marker::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned short>(stream, m_radius);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
