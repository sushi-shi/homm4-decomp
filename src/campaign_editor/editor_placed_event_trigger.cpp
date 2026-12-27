#include "stdafx.h"

#include "editor_placed_event_trigger.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_placed_event_trigger> const k_event_trigger_registration(k_adv_object_event_trigger);
	t_editor_adv_object_type_registration<t_editor_placed_event_trigger> const k_pandoras_box_registration(k_adv_object_pandoras_box);
}

VA(0x005823e0, 0x24)
void t_editor_placed_event_trigger::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00582410, 0x24)
void t_editor_placed_event_trigger::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00582440, 0x132)
std::auto_ptr<t_abstract_adv_object> t_editor_placed_event_trigger::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_placed_event_trigger(*this));
}

// The name of the event came with version 1.
VA(0x00582580, 0x15f)
bool t_editor_placed_event_trigger::read(std::streambuf& stream)
{
	std::string event_name;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1 && !read_string16(stream, event_name))
			throw t_streambuf_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_event_name.swap(event_name);
	return true;
}

VA(0x005826e0, 0xf2)
bool t_editor_placed_event_trigger::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		if (!write_string16(stream, m_event_name))
			throw t_streambuf_write_failure();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
