#include "fixed_ints.h"
#include "editor_discrete_event.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

// How much of each material an event may take or give: up to 9,999,999 gold and
// 99,999 of the others.
namespace
{
	class t_material_range_table : public t_material_ranges<k_gold, true>
	{
	};

	inline t_material_range_table const& get_material_ranges()
	{
		static t_material_range_table const k_ranges;

		return k_ranges;
	}

	inline bool is_valid_quantity(t_material material, i32 quantity)
	{
		t_material_range const& range = get_material_ranges()[material];

		return quantity >= range.minimum && quantity <= range.maximum;
	}
}

t_editor_discrete_event::t_editor_discrete_event(std::streambuf& stream, i32 version)
	: t_editor_script_event(stream, 0)
{
	try
	{
		stream >> m_message;
		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			i32 quantity = get<i32>(stream);

			if (!is_valid_quantity(material, quantity))
				throw t_read_failure();
			m_materials[material] = quantity;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

void t_editor_discrete_event::export_text(std::ostream& stream) const
{
	t_editor_script_event::export_text(stream);
	if (!m_message.empty())
		::export_text(stream, m_message);
}

bool t_editor_discrete_event::has_text() const
{
	return t_editor_script_event::has_text() || !m_message.empty();
}

// An event without a message has no line in the file.
void t_editor_discrete_event::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_event::import_text(stream);
		if (!m_message.empty())
			::import_text(stream).swap(m_message);
	}
	catch (t_import_text_error const&)
	{
		throw t_import_error();
	}
}

bool t_editor_discrete_event::read(std::streambuf& stream, i32 version)
{
	try
	{
		t_editor_discrete_event(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_discrete_event::write(std::streambuf& stream) const
{
	if (!t_editor_script_event::write(stream))
		return false;
	try
	{
		stream << m_message;
		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			i32 quantity = m_materials[material];

			put(stream, quantity);
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_material_range get_material_range(t_material material)
{
	return get_material_ranges()[material];
}
