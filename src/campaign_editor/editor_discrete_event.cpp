#include "stdafx.h"

#include "editor_discrete_event.h"

#include "streambuf_operators.h"

// How much of each material an event may take or give: up to 9,999,999 gold and
// 99,999 of the others.
//
// Evidence: the table is made at its first use by constructors that call each other: 0x005775b0
// sets the ranges of the materials 3 to 0 and calls 0x00577630, which sets 6 to 4. So one class for
// each material stands on top of that for the next one. All names in here are ours.
namespace
{
	template <int t_index>
	struct t_material_limit
	{
		enum
		{
			k_value = 99999
		};
	};

	template <>
	struct t_material_limit<k_gold>
	{
		enum
		{
			k_value = 9999999
		};
	};

	template <int t_index>
	class t_material_ranges : public t_material_ranges<t_index + 1>
	{
	public:
		t_material_ranges()
		{
			t_material_range& range = (*this)[t_index];

			range.minimum = -t_material_limit<t_index>::k_value;
			range.maximum = t_material_limit<t_index>::k_value;
		}
	};

	template <>
	class t_material_ranges<k_material_count> : public t_static_vector<t_material_range, k_material_count>
	{
	};

	class t_material_range_table : public t_material_ranges<0>
	{
	};

	inline t_material_range_table const& get_material_ranges()
	{
		static t_material_range_table const k_ranges;

		return k_ranges;
	}

	inline bool is_valid_quantity(t_material material, int quantity)
	{
		t_material_range const& range = get_material_ranges()[material];

		return quantity >= range.minimum && quantity <= range.maximum;
	}
}

VA(0x005770e0, 0x154)
t_editor_discrete_event::t_editor_discrete_event(std::streambuf& stream, int version)
	: t_editor_script_event(stream, 0)
{
	try
	{
		stream >> m_message;
		for (int i = 0; i < k_material_count; i++)
		{
			int quantity = get<int>(stream);

			if (!is_valid_quantity(t_material(i), quantity))
				throw t_read_failure();
			m_materials[i] = quantity;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

VA(0x00577260, 0x24)
void t_editor_discrete_event::export_text(std::ostream& stream) const
{
	t_editor_script_event::export_text(stream);
	if (!m_message.empty())
		::export_text(stream, m_message);
}

VA(0x00577290, 0x1e)
bool t_editor_discrete_event::has_text() const
{
	return t_editor_script_event::has_text() || !m_message.empty();
}

// An event without a message has no line in the file.
VA(0x005772b0, 0xe2)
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

VA(0x005773a0, 0xff)
bool t_editor_discrete_event::read(std::streambuf& stream, int version)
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

VA(0x005774a0, 0x106)
bool t_editor_discrete_event::write(std::streambuf& stream) const
{
	if (!t_editor_script_event::write(stream))
		return false;
	try
	{
		stream << m_message;
		for (int i = 0; i < k_material_count; i++)
		{
			int quantity = m_materials[i];

			put(stream, quantity);
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005775f0, 0x40)
t_material_range get_material_range(t_material material)
{
	return get_material_ranges()[material];
}
