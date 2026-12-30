#include "fixed_ints.h"
#include "editor_deletion_marker.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_deletion_marker> const k_registration(k_adv_object_deletion_marker);
}

void t_editor_deletion_marker::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_deletion_marker::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_deletion_marker::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_deletion_marker(*this));
}

// The name came with version 1.
bool t_editor_deletion_marker::read(std::streambuf& stream)
{
	std::string name;

	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1 && !read_string16(stream, name))
			throw t_streambuf_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_marker_name.swap(name);
	return true;
}

bool t_editor_deletion_marker::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		if (!write_string16(stream, m_marker_name))
			throw t_streambuf_write_failure();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
