#include "stdafx.h"

#include "editor_scenario_cut_scene_info.h"

#include "convert_newlines.h"
#include "enum_operators.h"
#include "external_string.h"
#include "static_vector.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = 0;

	template <class t_id>
	struct t_id_traits;

	template <>
	struct t_id_traits<t_scenario_cut_scene_image_id>
	{
		enum
		{
			k_count = k_scenario_cut_scene_image_count
		};
	};

	template <>
	struct t_id_traits<t_scenario_cut_scene_voice_over_id>
	{
		enum
		{
			k_count = k_scenario_cut_scene_voice_over_count
		};
	};

	// Both tables fill their names from the last ID down to the first.
	//
	// Evidence: 0x58b720 and 0x58bac0 call the copy constructor of the second name. That
	// needs one inline call fewer in each constructor than a common template has, which
	// would have to ask for its suffix. The constructors of the tables precede those of
	// the names after the functions that use them, so the compiler made them.
	template <t_scenario_cut_scene_image_id t_id>
	class t_image_names : public t_image_names<static_cast<t_scenario_cut_scene_image_id>(t_id + 1)>
	{
	public:
		t_image_names()
		{
			(*this)[t_id] = t_external_string(get_keyword(t_id) + ".cut_scene_image.camp_ed");
		}
	};

	template <>
	class t_image_names<k_scenario_cut_scene_image_count>
		: public t_static_vector<std::string, k_scenario_cut_scene_image_count>
	{
	};

	class t_image_name_table : public t_image_names<k_scenario_cut_scene_image_ambush>
	{
	};

	template <t_scenario_cut_scene_voice_over_id t_id>
	class t_voice_over_names : public t_voice_over_names<static_cast<t_scenario_cut_scene_voice_over_id>(t_id + 1)>
	{
	public:
		t_voice_over_names()
		{
			(*this)[t_id] = t_external_string(get_keyword(t_id) + ".cut_scene_vo.camp_ed");
		}
	};

	template <>
	class t_voice_over_names<k_scenario_cut_scene_voice_over_count>
		: public t_static_vector<std::string, k_scenario_cut_scene_voice_over_count>
	{
	};

	class t_voice_over_name_table : public t_voice_over_names<k_scenario_cut_scene_voice_over_chaos_a_prologue>
	{
	};

	// An unknown keyword and that of a picture or voice of an addition that is not installed are
	// errors here.
	template <class t_id>
	t_id get_id_from_keyword(std::string const& keyword)
	{
		t_id id;

		for (id = static_cast<t_id>(0); true; enum_incr(id))
		{
			if (id >= t_id_traits<t_id>::k_count)
				throw t_editor_scenario_cut_scene_info::t_read_failure();
			if (get_keyword(id) == keyword)
				break;
		}
		if (!is_available(id))
			throw t_editor_scenario_cut_scene_info::t_read_failure();
		return id;
	}

	VA(0x0058af90, 0xd6)
	std::string read_keyword(std::streambuf& stream)
	{
		std::string result;

		if (!read_string16(stream, result))
			throw t_editor_scenario_cut_scene_info::t_read_failure();
		return result;
	}

	t_scenario_cut_scene_image_id read_image_id(std::streambuf& stream)
	{
		return get_id_from_keyword<t_scenario_cut_scene_image_id>(read_keyword(stream));
	}

	t_scenario_cut_scene_voice_over_id read_voice_over_id(std::streambuf& stream)
	{
		std::string const keyword = read_keyword(stream);

		if (keyword.empty())
			return k_scenario_cut_scene_voice_over_none;
		return get_id_from_keyword<t_scenario_cut_scene_voice_over_id>(keyword);
	}
}

VA(0x0058b090, 0x1a7)
t_editor_scenario_cut_scene_info::t_editor_scenario_cut_scene_info(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			throw t_read_failure();
		if (!read_string16(stream, m_text))
			throw t_read_failure();
		remove_carriage_returns(m_text).swap(m_text);
		m_image_id = read_image_id(stream);
		m_voice_over_id = read_voice_over_id(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

VA(0x0058b240, 0x15)
void t_editor_scenario_cut_scene_info::export_text(std::ostream& stream) const
{
	if (!m_text.empty())
		::export_text(stream, m_text);
}

VA(0x0058b260, 0xb)
bool t_editor_scenario_cut_scene_info::has_text() const
{
	return !m_text.empty();
}

VA(0x0058b270, 0xf7)
void t_editor_scenario_cut_scene_info::import_text(std::istream& stream)
{
	try
	{
		if (!m_text.empty())
			::import_text(stream).swap(m_text);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_scenario_cut_scene_info, t_import_text_error>();
	}
}

VA(0x0058b4e0, 0x173)
bool t_editor_scenario_cut_scene_info::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		if (!write_string16(stream, m_text) || !write_string16(stream, get_keyword(m_image_id))
		    || !write_string16(stream, get_keyword(m_voice_over_id)))
			return false;
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}

VA(0x0058b660, 0x70)
bool operator==(t_editor_scenario_cut_scene_info const& left, t_editor_scenario_cut_scene_info const& right)
{
	return left.get_text() == right.get_text() && left.get_image_id() == right.get_image_id()
	    && left.get_voice_over_id() == right.get_voice_over_id();
}

VA(0x0058b6d0, 0x3c)
std::string const& get_name(t_scenario_cut_scene_image_id id)
{
	static t_image_name_table const table;

	return table[id];
}

VA(0x0058ba70, 0x3c)
std::string const& get_name(t_scenario_cut_scene_voice_over_id id)
{
	static t_voice_over_name_table const table;

	return table[id];
}
