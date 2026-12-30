#include "stdafx.h"

#include "campaign_doc.h"

#include <string.h>

#include <algorithm>
#include <deque>
#include <fstream>
#include <stdexcept>

#include "campaign_editor_strings.h"
#include "compressed_filter.h"
#include "creature_traits.h"
#include "direction.h"
#include "edit_adv_object.h"
#include "edit_adv_object_context.h"
#include "edit_adventure_map.h"
#include "edit_campaign_properties.h"
#include "editor_adv_object.h"
#include "editor_adv_object_subtype_getter.h"
#include "editor_army.h"
#include "editor_army_stack.h"
#include "editor_army_stack_visitor.h"
#include "editor_army_troops.h"
#include "editor_campaign.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_ownable_adv_object.h"
#include "editor_system_adv_object.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "footprint.h"
#include "format_string.h"
#include "hero_class_properties.h"
#include "installed_expansion.h"
#include "map_level.h"
#include "map_sizes.h"
#include "map_window.h"
#include "mfc_file_buffer.h"
#include "new_campaign_dialog.h"
#include "obstacle_paint_brush.h"
#include "place_object_callback_params.h"
#include "player_color.h"
#include "prompt_for_file_name.h"
#include "replace_keywords.h"
#include "resource.h"
#include "rock_terrain.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "text_tag.h"
#include "transition_calculator.h"

char const k_text_file_extension[] = "txt";

namespace
{
	int const k_first_file_version = 3;
	int const k_file_version_with_campaigns = 21; // before, a file held one map
	int const k_file_version_with_transitions = 22; // before, those of the terrain are made when the file is read
	int const k_file_version = k_file_version_with_transitions;
	char const k_signature[] = "H4CAMPAIGN";

	// The marks in the file with the texts of a campaign.
	char const k_single_tag[] = "single";
	char const k_multi_tag[] = "multi";
	char const k_begin_tag[] = "begin";
	char const k_end_tag[] = "end";
	char const k_campaign_name_tag[] = "campaign_name";
	char const k_campaign_description_tag[] = "campaign_description";
	char const k_campaign_carryin_name_tag[] = "campaign_carryin_name_%d";
	char const k_campaign_position_choice_tag[] = "campaign_position_choice_text_checkpoint";

	t_external_string const k_gathering_storm_required_str("gathering_storm_required_error");
	t_external_string const k_x2_required_str("x2_required_error");

	class t_army_stack_alignment_getter : private t_editor_army_stack_visitor
	{
	public:
		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

		t_town_type get_alignment(t_editor_army_stack const& stack)
		{
			stack.accept(*this);
			return m_alignment;
		}

	private:
		t_town_type m_alignment;
	};

	VA(0x00461890, 0x19)
	void t_army_stack_alignment_getter::visit(t_editor_creature_stack const& stack)
	{
		m_alignment = get_traits(stack.get_creature_type()).alignment;
	}

	VA(0x004618b0, 0x26)
	void t_army_stack_alignment_getter::visit(t_editor_hero const& hero)
	{
		if (hero.get_class() != k_hero_class_none)
			m_alignment = ::get_alignment(hero.get_class());
		else
			m_alignment = k_town_none;
	}

	// Variable names added while a dialog is open are local to the edit.
	// Keep using the map's set until the first addition.
	class t_internal_edit_context : public t_edit_adv_object_context
	{
	public:
		t_internal_edit_context(t_editor_campaign const& campaign, int map_id);

		virtual void                     add_boolean_variable_name(std::string const& name) const;
		virtual void                     add_numeric_variable_name(std::string const& name) const;
		virtual t_editor_name_set const& get_boolean_variable_names() const;
		virtual t_editor_name_set const& get_campaign_hero_names() const;
		virtual t_editor_name_set const& get_deletion_marker_names() const;
		virtual t_editor_name_set const& get_hero_names() const;
		virtual t_editor_name_set const& get_numeric_variable_names() const;
		virtual t_editor_name_set const& get_placed_event_names() const;
		virtual t_editor_name_set const& get_town_names() const;
		virtual t_town_type              get_town_type() const;
		virtual t_editor_name_set const& get_triggerable_event_names() const;
		virtual bool                     has_players() const;

	private:
		t_editor_adventure_map const& get_map() const
		{
			return m_campaign.get_map(m_map_id);
		}

		t_editor_campaign const&               m_campaign;
		int                                    m_map_id;
		mutable t_owned_ptr<t_editor_name_set> m_boolean_variable_names;
		mutable t_owned_ptr<t_editor_name_set> m_numeric_variable_names;
		mutable t_owned_ptr<t_editor_name_set> m_campaign_hero_names;
	}; // SIZE(t_internal_edit_context, 0x18)

	t_internal_edit_context::t_internal_edit_context(t_editor_campaign const& campaign, int map_id)
		: m_campaign(campaign), m_map_id(map_id)
	{
	}

	VA(0x004618e0, 0x12a)
	void t_internal_edit_context::add_boolean_variable_name(std::string const& name) const
	{
		if (m_boolean_variable_names.get() == NULL)
			m_boolean_variable_names.reset(new t_editor_name_set(m_campaign.get_map(m_map_id).get_boolean_variable_names()));
		m_boolean_variable_names->insert(name);
	}

	VA(0x00461a10, 0x12a)
	void t_internal_edit_context::add_numeric_variable_name(std::string const& name) const
	{
		if (m_numeric_variable_names.get() == NULL)
			m_numeric_variable_names.reset(new t_editor_name_set(m_campaign.get_map(m_map_id).get_numeric_variable_names()));
		m_numeric_variable_names->insert(name);
	}

	VA(0x00461b40, 0x1d)
	t_editor_name_set const& t_internal_edit_context::get_boolean_variable_names() const
	{
		if (m_boolean_variable_names.get() != NULL)
			return *m_boolean_variable_names;
		return get_map().get_boolean_variable_names();
	}

	void collect_names(t_editor_name_set& all, t_editor_name_set const& names)
	{
		for (t_editor_name_set::const_iterator end = names.end(), name = names.begin(); name != end; ++name)
			all.insert(*name);
	}

	// Only heroes from scenarios before this one are available.
	VA(0x00461b60, 0x108)
	t_editor_name_set const& t_internal_edit_context::get_campaign_hero_names() const
	{
		if (m_campaign_hero_names.get() == NULL)
		{
			m_campaign_hero_names.reset(new t_editor_name_set);
			int position = m_campaign.get_map_position(m_map_id);

			while (position > 0)
			{
				--position;

				int map_id = m_campaign.get_map_id(position);

				collect_names(*m_campaign_hero_names, m_campaign.get_map(map_id).get_hero_names());
			}
		}
		return *m_campaign_hero_names;
	}

	VA(0x00461c70, 0x15)
	t_editor_name_set const& t_internal_edit_context::get_deletion_marker_names() const
	{
		return get_map().get_deletion_marker_names();
	}

	VA(0x00461c90, 0x15)
	t_editor_name_set const& t_internal_edit_context::get_hero_names() const
	{
		return get_map().get_hero_names();
	}

	VA(0x00461cb0, 0x1d)
	t_editor_name_set const& t_internal_edit_context::get_numeric_variable_names() const
	{
		if (m_numeric_variable_names.get() != NULL)
			return *m_numeric_variable_names;
		return get_map().get_numeric_variable_names();
	}

	VA(0x00461cd0, 0x15)
	t_editor_name_set const& t_internal_edit_context::get_placed_event_names() const
	{
		return get_map().get_placed_event_names();
	}

	VA(0x00461cf0, 0x15)
	t_editor_name_set const& t_internal_edit_context::get_town_names() const
	{
		return get_map().get_town_names();
	}

	t_town_type t_internal_edit_context::get_town_type() const
	{
		return k_town_none;
	}

	VA(0x00461d10, 0x15)
	t_editor_name_set const& t_internal_edit_context::get_triggerable_event_names() const
	{
		return get_map().get_triggerable_event_names();
	}

	bool t_internal_edit_context::has_players() const
	{
		return true;
	}

	class t_file_io_failure : public CException
	{
	public:
		t_file_io_failure(bool auto_delete = true)
			: CException(auto_delete)
		{
		}

		virtual BOOL GetErrorMessage(LPTSTR text, UINT max_error, PUINT help_context = NULL);
		virtual std::string get_message() const = 0;
		virtual std::string get_message(char const* file_name) const = 0;
	};

	VA(0x00461d30, 0x77)
	BOOL t_file_io_failure::GetErrorMessage(LPTSTR text, UINT max_error, PUINT help_context)
	{
		if (max_error > 0)
		{
			strncpy(text, get_message().c_str(), max_error);
			text[max_error - 1] = 0;
		}
		if (help_context != NULL)
			*help_context = 0;
		return TRUE;
	}

	class t_campaign_file_load_failure : public t_file_io_failure
	{
	public:
		t_campaign_file_load_failure(bool auto_delete = true)
			: t_file_io_failure(auto_delete)
		{
		}

		virtual std::string get_message() const;
	};

	VA(0x00461db0, 0x14b)
	std::string t_campaign_file_load_failure::get_message() const
	{
		return k_failed_to_load_campaign_file_str.get();
	}

	class t_campaign_file_invalid : public t_campaign_file_load_failure
	{
	public:
		virtual std::string get_message(char const* file_name) const;
	};

	VA(0x00461f00, 0x3c)
	std::string t_campaign_file_invalid::get_message(char const* file_name) const
	{
		return format_string(k_campaign_file_invalid_fmt_str.get(), file_name);
	}

	class t_unsupported_campaign_file : public t_campaign_file_load_failure
	{
	public:
		t_unsupported_campaign_file(int expansion)
			: m_expansion(expansion)
		{
		}

		virtual std::string get_message(char const* file_name) const;

	private:
		int m_expansion;
	};

	VA(0x00461f60, 0x152)
	std::string t_unsupported_campaign_file::get_message(char const* file_name) const
	{
		if (m_expansion == k_gathering_storm)
			return k_gathering_storm_required_str.get();
		return k_x2_required_str.get();
	}

	class t_incorrect_campaign_file_format_version : public t_campaign_file_load_failure
	{
	public:
		t_incorrect_campaign_file_format_version(int version)
			: m_version(version)
		{
		}

		virtual std::string get_message(char const* file_name) const;

	private:
		int m_version;
	};

	VA(0x004620c0, 0x42)
	std::string t_incorrect_campaign_file_format_version::get_message(char const* file_name) const
	{
		return format_string(k_incorrect_campaign_version_str.get(), file_name, k_file_version, m_version);
	}

	class t_campaign_file_is_not_single_scenario : public t_campaign_file_load_failure
	{
	public:
		t_campaign_file_is_not_single_scenario();

		virtual std::string get_message(char const* file_name) const;
	};

	t_campaign_file_is_not_single_scenario::t_campaign_file_is_not_single_scenario()
	{
	}

	VA(0x00462110, 0x124)
	std::string t_campaign_file_is_not_single_scenario::get_message(char const* file_name) const
	{
		return replace_keywords(k_file_is_not_single_scenario_fmt_str, "%file_name", file_name);
	}

	class t_campaign_file_save_failure : public t_file_io_failure
	{
	public:
		virtual std::string get_message() const;
		virtual std::string get_message(char const* file_name) const;
	};

	VA(0x00462240, 0x14b)
	std::string t_campaign_file_save_failure::get_message() const
	{
		return k_failed_to_save_campaign_file_str.get();
	}

	VA(0x00462390, 0x3c)
	std::string t_campaign_file_save_failure::get_message(char const* file_name) const
	{
		return format_string(k_failed_to_save_campaign_file_fmt_str.get(), file_name);
	}

	class t_text_file_import_failure : public t_file_io_failure
	{
	public:
		t_text_file_import_failure();

		virtual std::string get_message() const;
		virtual std::string get_message(char const* file_name) const;
	};

	t_text_file_import_failure::t_text_file_import_failure()
	{
	}

	VA(0x004623d0, 0x14b)
	std::string t_text_file_import_failure::get_message() const
	{
		return k_failed_to_import_text_str.get();
	}

	VA(0x00462520, 0x124)
	std::string t_text_file_import_failure::get_message(char const* file_name) const
	{
		return replace_keywords(k_failed_to_import_text_fmt_str, "%file_name", file_name);
	}

	class t_campaign_doc_body_creater : private t_editor_campaign_visitor
	{
	public:
		t_campaign_doc_body_creater(t_campaign_doc& document)
			: m_document(document)
		{
		}

		std::auto_ptr<t_campaign_doc_body> create(t_editor_campaign& campaign);
		virtual void visit(t_editor_multi_scenario_campaign& campaign);
		virtual void visit(t_editor_single_scenario_campaign& campaign);

	private:
		t_campaign_doc&                    m_document;
		std::auto_ptr<t_campaign_doc_body> m_body;
	};

	VA(0x00462650, 0x2e)
	std::auto_ptr<t_campaign_doc_body> t_campaign_doc_body_creater::create(t_editor_campaign& campaign)
	{
		campaign.accept(*this);
		return m_body;
	}

	VA(0x00462680, 0x135)
	void t_campaign_doc_body_creater::visit(t_editor_multi_scenario_campaign& campaign)
	{
		m_body = std::auto_ptr<t_campaign_doc_body>(new t_multi_scenario_campaign_doc_body(m_document, campaign));
	}

	VA(0x004627c0, 0x12f)
	void t_campaign_doc_body_creater::visit(t_editor_single_scenario_campaign& campaign)
	{
		m_body = std::auto_ptr<t_campaign_doc_body>(new t_single_scenario_campaign_doc_body(m_document, campaign));
	}

	// Recalculate transitions when opening an old campaign.
	//
	// Evidence: the adapter from the type information belongs to the inlined set_transitions.
	// The outer function visits every row on every level of the map.
	VA(0x004628f0, 0x10e)
	void update_transitions(t_editor_adventure_map& map)
	{
		t_transition_calculator calculator;
		int size = map.get_size();
		int levels = map.get_num_levels();
		t_level_map_point_2d point;

		for (point.level = 0; point.level < levels; ++point.level)
		{
			for (point.row = 0; point.row < size; ++point.row)
			{
				int start = map.get_row_start(point.row);
				int end = map.get_row_end(point.row);

				for (point.column = start; point.column < end; ++point.column)
					calculator.set_transitions(map, point);
			}
		}
	}

	VA(0x00462a00, 0x13e)
	void read_header(std::streambuf& stream, int& version)
	{
		char signature[sizeof(k_signature) - 1];

		if (read(stream, signature, sizeof(signature)) != sizeof(signature) ||
		    memcmp(signature, k_signature, sizeof(signature)) != 0)
			throw new t_campaign_file_invalid();
		int file_version = get<int>(stream);

		if (file_version < k_first_file_version || file_version > k_file_version)
			throw new t_incorrect_campaign_file_format_version(file_version);
		version = file_version;
	}

	VA(0x00462b40, 0xdd)
	std::auto_ptr<t_editor_single_scenario_campaign> read_old_campaign(std::streambuf& stream, int version,
	                                                              std::string const& name)
	{
		t_owned_ptr<t_editor_single_scenario_campaign> campaign;

		try
		{
			t_editor_adventure_map map(stream, version, name);

			campaign.reset(new t_editor_single_scenario_campaign(map));
		}
		catch (t_editor_adventure_map::t_load_failure const&)
		{
			throw new t_campaign_file_invalid();
		}
		return std::auto_ptr<t_editor_single_scenario_campaign>(campaign.release());
	}

	template <class t_campaign>
	std::auto_ptr<t_campaign> read_campaign(std::streambuf& stream)
	{
		t_owned_ptr<t_campaign> result;

		try
		{
			result.reset(new t_campaign(stream));
		}
		catch (typename t_campaign::t_load_failure const&)
		{
			throw new t_campaign_file_invalid();
		}
		return std::auto_ptr<t_campaign>(result.release());
	}

	void update_transitions(t_editor_campaign& campaign)
	{
		int count = campaign.get_map_count();

		for (int i = 0; i < count; ++i)
			update_transitions(campaign.get_map(campaign.get_map_id(i)));
	}

	// Before version 21 the compressed stream goes straight on into one map.
	VA(0x00462c20, 0x22c)
	std::auto_ptr<t_editor_campaign> load_campaign(std::streambuf& stream, std::string const& name)
	{
		t_owned_ptr<t_editor_campaign> campaign;

		try
		{
			int version;

			try
			{
				t_inflate_filter filter(stream);

				read_header(filter, version);
				if (version < k_file_version_with_campaigns)
					return std::auto_ptr<t_editor_campaign>(read_old_campaign(filter, version, name).release());
			}
			catch (t_inflate_filter::t_data_error const&)
			{
				throw new t_campaign_file_invalid();
			}
			bool multiple = get<unsigned char>(stream) != 0;

			if (multiple)
				campaign.reset(read_campaign<t_editor_multi_scenario_campaign>(stream).release());
			else
				campaign.reset(read_campaign<t_editor_single_scenario_campaign>(stream).release());

			if (version < k_file_version_with_transitions)
				update_transitions(*campaign);
		}
		catch (t_streambuf_read_failure const&)
		{
			throw new t_campaign_file_invalid();
		}
		return std::auto_ptr<t_editor_campaign>(campaign.release());
	}

	VA(0x00462e90, 0x21b)
	std::auto_ptr<t_editor_single_scenario_campaign> load_single_scenario(std::streambuf& stream, std::string const& name)
	{
		std::auto_ptr<t_editor_single_scenario_campaign> campaign;

		try
		{
			try
			{
				t_inflate_filter filter(stream);
				int version;

				read_header(filter, version);
				if (version < k_file_version_with_campaigns)
					return read_old_campaign(filter, version, name);
			}
			catch (t_inflate_filter::t_data_error const&)
			{
				throw new t_campaign_file_invalid();
			}
			bool multiple = get<unsigned char>(stream) != 0;

			if (multiple)
				throw new t_campaign_file_is_not_single_scenario();
			campaign = read_campaign<t_editor_single_scenario_campaign>(stream);
		}
		catch (t_streambuf_read_failure const&)
		{
			throw new t_campaign_file_invalid();
		}
		return campaign;
	}

	class t_campaign_saver : private t_editor_campaign_visitor
	{
	public:
		t_campaign_saver(std::streambuf& stream, std::string const& name)
			: m_stream(stream), m_name(name)
		{
		}

		void save(t_editor_campaign& campaign)
		{
			campaign.accept(*this);
		}

		virtual void visit(t_editor_multi_scenario_campaign& campaign);
		virtual void visit(t_editor_single_scenario_campaign& campaign);

	private:
		std::streambuf&    m_stream;
		std::string const& m_name;
	};

	VA(0x004630b0, 0xdd)
	void t_campaign_saver::visit(t_editor_multi_scenario_campaign& campaign)
	{
		if (!campaign.is_name_set())
			campaign.set_name(m_name, true);
		m_stream << true;
		if (!campaign.write(m_stream))
			throw new t_campaign_file_save_failure();
	}

	VA(0x00463190, 0xdd)
	void t_campaign_saver::visit(t_editor_single_scenario_campaign& campaign)
	{
		if (!campaign.get_map().is_map_name_set())
			campaign.get_map().set_map_name(m_name);
		m_stream << false;
		if (!campaign.write(m_stream))
			throw new t_campaign_file_save_failure();
	}

	// The file of a campaign. The head is not compressed, a map is:
	//
	//   0            10        14        15
	//   +------------+---------+---------+--------------------------------------
	//   | H4CAMPAIGN | version |    1    | campaign of several maps
	//   +------------+---------+---------+--------------------------------------
	//   | H4CAMPAIGN | version |    0    | one map
	//   +------------+---------+---------+--------------------------------------
	VA(0x00463270, 0x129)
	void save_campaign(std::streambuf& stream, t_editor_campaign& campaign, std::string const& name)
	{
		if (write(stream, k_signature, sizeof(k_signature) - 1) != sizeof(k_signature) - 1)
			throw new t_campaign_file_save_failure();
		try
		{
			stream << k_file_version;
			t_campaign_saver saver(stream, name);

			saver.save(campaign);
		}
		catch (t_streambuf_write_failure const&)
		{
			throw new t_campaign_file_save_failure();
		}
	}

	// An object that blocks movement can be erased from its blocking cells.
	// For a passable object any cell of its footprint will do.
	VA(0x004633b0, 0x1ab)
	void collect_objects(t_editor_adventure_map const& map, t_level_map_point_2d const& point, t_vector_set<int>& ids)
	{
		t_editor_adventure_tile const& tile = map.get_const_tile(point);
		int count = tile.get_intersecting_object_count();

		for (int i = 0; i < count; ++i)
		{
			int id = tile.get_intersecting_object_id(i);

			if (ids.find(id) != ids.end())
				continue;
			t_editor_adv_object const& object = map.get_editor_object(id);

			if (get_subtype<t_editor_system_adv_object>(object) != NULL)
				continue;
			t_footprint const& footprint = object.get_footprint();

			if (footprint.are_any_cells_impassable())
			{
				t_map_point_2d cell = point;

				cell -= map.get_object_pos(id);
				if (footprint.is_cell_impassable(cell))
					ids.insert(id);
			}
			else
				ids.insert(id);
		}
	}

	VA(0x00463560, 0xff)
	t_vector_set<int> get_objects(t_editor_adventure_map const& map, int level, t_vector_set<t_map_point_2d> const& points)
	{
		t_vector_set<int> ids;

		for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), point = points.begin(); point != end; ++point)
			collect_objects(map, t_level_map_point_2d(*point, level), ids);
		return ids;
	}

	VA(0x00463660, 0x18a)
	t_vector_set<t_map_point_2d> with_neighbors(t_editor_adventure_map const& map,
	                                            t_vector_set<t_map_point_2d> const& points)
	{
		t_vector_set<t_map_point_2d> result(points);

		for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), point = points.begin(); point != end; ++point)
		{
			for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d neighbor = *point + get_direction_offset(direction);

				if (map.is_valid(neighbor))
					result.insert(neighbor);
			}
		}
		return result;
	}

	// An army of sea creatures needs no boat. Otherwise the first stack
	// with a known alignment chooses the boat.
	VA(0x004637f0, 0xc1)
	void put_in_boat(t_editor_army& army)
	{
		if (army.get_boat_type() != k_town_none)
			return;
		t_editor_army_troops const& troops = army.get_troops();
		int i;

		for (i = 0; true; ++i)
		{
			if (i >= t_editor_army_troops::k_stack_count)
				return;
			t_editor_army_stack const* stack = troops.get_stack(i);

			if (stack != NULL)
			{
				t_editor_creature_stack const* creatures = dynamic_cast<t_editor_creature_stack const*>(stack);

				if (creatures == NULL || !is_sea_creature(creatures->get_creature_type()))
					break;
			}
		}
		static t_army_stack_alignment_getter getter;

		for (i = 0; i < t_editor_army_troops::k_stack_count; ++i)
		{
			t_editor_army_stack const* stack = troops.get_stack(i);

			if (stack != NULL)
			{
				t_town_type alignment = getter.get_alignment(*stack);

				if (alignment != k_town_none)
				{
					army.set_boat_type(alignment);
					break;
				}
			}
		}
	}

	// An empty boat stays a boat when it is moved onto land.
	inline void take_out_of_boat(t_editor_army& army)
	{
		if (army.get_boat_type() != k_town_none)
		{
			t_editor_army_troops const& troops = army.get_troops();

			for (int i = 0; i < t_editor_army_troops::k_stack_count; ++i)
			{
				if (troops.get_stack(i) != NULL)
				{
					army.set_boat_type(k_town_none);
					break;
				}
			}
		}
	}

	class t_float_object
	{
	public:
		t_float_object(t_editor_adventure_map& map, int id)
			: m_map(map), m_id(id)
		{
			m_map.float_object(id);
		}
		~t_float_object();

	private:
		t_editor_adventure_map& m_map;
		int                     m_id;
	};

	inline bool is_on_water(t_editor_adventure_map const& map, t_level_map_point_2d const& point)
	{
		return map.get_tile(point).get_terrain() == k_terrain_water;
	}

	VA(0x004638e0, 0x12b)
	void update_boat(t_editor_adventure_map& map, int id)
	{
		t_editor_adventure_map const& const_map = map;
		t_editor_adv_object const& object = const_map.get_editor_object(id);
		t_editor_army const* army = dynamic_cast<t_editor_army const*>(&object);

		if (army != NULL)
		{
			bool in_boat = army->get_boat_type() != k_town_none;
			t_level_map_point_2d pos = map.get_object_pos(id);
			bool water = is_on_water(map, pos);

			if (in_boat != water)
			{
				t_editor_adv_object& editable = map.get_editor_object(id);
				t_editor_army* changed = dynamic_cast<t_editor_army*>(&editable);
				t_float_object lifted(map, id);

				if (water)
					put_in_boat(*changed);
				else
					take_out_of_boat(*changed);
			}
		}
	}

	VA(0x00463a10, 0x48)
	t_float_object::~t_float_object()
	{
		try
		{
			m_map.sink_object(m_id);
		}
		catch (...)
		{
		}
	}

	inline t_editor_abstract_playable_adv_object const* get_playable(t_editor_adv_object const* object)
	{
		t_editor_abstract_playable_adv_object const* playable =
			dynamic_cast<t_editor_abstract_playable_adv_object const*>(object);

		return playable != NULL && playable->is_playable() ? playable : NULL;
	}

	inline void add_player(t_editor_adventure_map& map, t_player_color color)
	{
		if (color != k_player_gray && !map.is_player_present(color))
			map.add_player(color);
	}

	inline void remove_player(t_editor_adventure_map& map, t_player_color color)
	{
		t_editor_adventure_map const& const_map = map;

		if (color != k_player_gray && !const_map.get_player_info(color).has_objects())
			map.remove_player(color);
	}

	VA(0x00463a60, 0x14b)
	int place_map_object(t_editor_adventure_map& map, std::auto_ptr<t_editor_adv_object> object,
	                     t_level_map_point_2d const& pos)
	{
		t_editor_army* army = dynamic_cast<t_editor_army*>(object.get());

		if (army != NULL)
		{
			if (is_on_water(map, pos))
				put_in_boat(*army);
			else
				take_out_of_boat(*army);
		}
		t_editor_abstract_playable_adv_object const* playable = get_playable(object.get());

		if (playable != NULL)
			add_player(map, playable->get_owner());
		return map.place_object(object, pos);
	}

	VA(0x00463bb0, 0xbc)
	std::auto_ptr<t_editor_adv_object> remove_map_object(t_editor_adventure_map& map, int id)
	{
		std::auto_ptr<t_editor_adv_object>           object(map.remove_object(id));
		t_editor_abstract_playable_adv_object const* playable = get_playable(object.get());

		if (playable != NULL)
			remove_player(map, playable->get_owner());
		return object;
	}

	void remove_map_objects(t_editor_adventure_map& map, t_vector_set<int> const& ids)
	{
		for (t_vector_set<int>::const_iterator end = ids.end(), it = ids.begin(); it != end; ++it)
			remove_map_object(map, *it);
	}

	VA(0x00463c70, 0x166)
	std::auto_ptr<t_editor_adv_object> replace_object(t_editor_adventure_map& map, int id,
	                                                std::auto_ptr<t_editor_adv_object> object)
	{
		t_editor_abstract_playable_adv_object const* playable = get_playable(object.get());

		if (playable != NULL)
			add_player(map, playable->get_owner());

		object = map.replace_object(id, object);
		playable = get_playable(object.get());
		if (playable != NULL)
			remove_player(map, playable->get_owner());
		return object;
	}

	VA(0x00463de0, 0x1e2)
	void get_file_filter(t_campaign_doc& document, std::string& filter_name, std::string& extension)
	{
		CDocTemplate* doc_template = document.GetDocTemplate();
		CString text;
		std::string name;

		if (doc_template->GetDocString(text, CDocTemplate::filterName))
		{
			name = text;
			text.Empty();
		}
		std::string ext;

		if (doc_template->GetDocString(text, CDocTemplate::filterExt))
			ext = text;
		filter_name.swap(name);
		extension.swap(ext);
	}

	VA(0x00463fd0, 0xee)
	std::string get_file_name(std::string const& path)
	{
		char name[_MAX_FNAME];

		_splitpath(path.c_str(), NULL, NULL, name, NULL);
		return name;
	}

	VA(0x004640c0, 0x280)
	std::string get_text_file_name(t_campaign_doc const& document)
	{
		std::string name(document.GetTitle());
		std::string::size_type dot = name.rfind('.');

		if (dot != std::string::npos)
			name.erase(dot + 1);
		else
			name += '.';
		name += k_text_file_extension;
		return name;
	}

	bool prompt_for_text_file_name(t_campaign_doc const& document, bool is_open, std::string& path)
	{
		return prompt_for_file_name(get_text_file_name(document), k_text_file_filter_name_str,
		                            std::string(".") + k_text_file_extension, is_open, path);
	}
}

void t_editor_campaign_visitor::visit(t_editor_multi_scenario_campaign& campaign)
{
	visit(static_cast<t_editor_multi_scenario_campaign const&>(campaign));
}

void t_editor_campaign_visitor::visit(t_editor_multi_scenario_campaign const& campaign)
{
}

void t_editor_campaign_visitor::visit(t_editor_single_scenario_campaign& campaign)
{
	visit(static_cast<t_editor_single_scenario_campaign const&>(campaign));
}

void t_editor_campaign_visitor::visit(t_editor_single_scenario_campaign const& campaign)
{
}

void t_campaign_doc_body_viewer::on_adv_object_moved(int map_id, int object_id)
{
}

void t_campaign_doc_body_viewer::on_adv_object_moved(int map_id, int object_id, int level,
                                                     t_vector_set<t_map_point_2d> const& points,
                                                     std::map<int, int> const& height_changes)
{
}

void t_campaign_doc_body_viewer::on_adv_object_placed(int map_id, int object_id)
{
}

void t_campaign_doc_body_viewer::on_adv_object_placed(int map_id, int object_id, int level,
                                                      t_vector_set<t_map_point_2d> const& points,
                                                      std::map<int, int> const& height_changes)
{
}

void t_campaign_doc_body_viewer::on_adv_object_removed(int map_id, t_editor_adv_object const& object,
                                                       t_level_map_point_2d const& pos)
{
}

void t_campaign_doc_body_viewer::on_closing()
{
}

void t_campaign_doc_body_viewer::on_map_properties_changed(int map_id)
{
}

void t_campaign_doc_body_viewer::on_moving_adv_object(int map_id, int object_id)
{
}

void t_campaign_doc_body_viewer::on_multiple_adv_objects_placed(int map_id,
                                                                t_vector_set<int> const& object_ids,
                                                                std::vector<t_vector_set<t_map_point_2d> > const& points,
                                                                std::map<int, int> const&                         height_changes)
{
}

void t_campaign_doc_body_viewer::on_multiple_adv_objects_removed(int map_id)
{
}

void t_campaign_doc_body_viewer::on_num_levels_changed(int map_id)
{
}

void t_campaign_doc_body_viewer::on_obstacle_area_changed(int map_id)
{
}

void t_campaign_doc_body_viewer::on_redo()
{
}

void t_campaign_doc_body_viewer::on_removing_adv_object(int map_id, int object_id)
{
}

void t_campaign_doc_body_viewer::on_removing_multiple_adv_objects(int map_id,
                                                                  t_vector_set<int> const& object_ids)
{
}

void t_campaign_doc_body_viewer::on_rock_terrain_changed(int map_id, int level,
                                                         t_vector_set<t_map_point_2d> const& points,
                                                         t_vector_set<int> const& object_ids)
{
}

void t_campaign_doc_body_viewer::on_terrain_changed(int map_id, int level,
                                                    t_vector_set<t_map_point_2d> const& points)
{
}

void t_campaign_doc_body_viewer::on_terrain_changed(int map_id, int level,
                                                    t_vector_set<t_map_point_2d> const& points,
                                                    std::map<int, int> const& height_changes)
{
}

void t_campaign_doc_body_viewer::on_undo()
{
}

void t_campaign_doc_body_visitor::visit(t_multi_scenario_campaign_doc_body& body)
{
	visit(static_cast<t_multi_scenario_campaign_doc_body const&>(body));
}

void t_campaign_doc_body_visitor::visit(t_multi_scenario_campaign_doc_body const& body)
{
}

void t_campaign_doc_body_visitor::visit(t_single_scenario_campaign_doc_body& body)
{
	visit(static_cast<t_single_scenario_campaign_doc_body const&>(body));
}

void t_campaign_doc_body_visitor::visit(t_single_scenario_campaign_doc_body const& body)
{
}

void t_multi_scenario_campaign_doc_body_viewer::on_map_inserted(int map_id)
{
}

void t_multi_scenario_campaign_doc_body_viewer::on_map_moved(int map_id, int old_position, int new_position)
{
}

void t_multi_scenario_campaign_doc_body_viewer::on_map_properties_changed(int map_id)
{
}

void t_multi_scenario_campaign_doc_body_viewer::on_moving_map(int map_id, int old_position, int new_position)
{
}

void t_multi_scenario_campaign_doc_body_viewer::on_removing_map(int map_id)
{
}

namespace
{
	// A viewer can remove itself or another viewer during a notification.
	template <class t_viewer, class t_function>
	void notify(t_vector_set<t_viewer> const& viewers, t_function const& function)
	{
		std::vector<t_viewer> copy(viewers.size());

		std::copy(viewers.begin(), viewers.end(), copy.begin());
		std::vector<t_viewer>::const_iterator end = copy.end();
		for (std::vector<t_viewer>::const_iterator it = copy.begin(); it != end; ++it)
			function(*it);
	}

	class t_notification
	{
	public:
		typedef void (t_campaign_doc_body_viewer::*t_method)();

		t_notification(t_method method)
			: m_method(method)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			(viewer->*m_method)();
		}

	private:
		t_method m_method;
	};

	template <void (t_campaign_doc_body_viewer::*t_method)(int)>
	class t_map_notification
	{
	public:
		t_map_notification(int map_id)
			: m_map_id(map_id)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const;

	private:
		int m_map_id;
	};

	template <void (t_campaign_doc_body_viewer::*t_method)(int)>
	void t_map_notification<t_method>::operator()(t_campaign_doc_body_viewer* viewer) const
	{
		(viewer->*t_method)(m_map_id);
	}

	template <void (t_campaign_doc_body_viewer::*t_method)(int, int)>
	class t_object_notification
	{
	public:
		t_object_notification(int map_id, int object_id)
			: m_map_id(map_id), m_object_id(object_id)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const;

	private:
		int m_map_id;
		int m_object_id;
	};

	template <void (t_campaign_doc_body_viewer::*t_method)(int, int)>
	void t_object_notification<t_method>::operator()(t_campaign_doc_body_viewer* viewer) const
	{
		(viewer->*t_method)(m_map_id, m_object_id);
	}

	template <void (t_campaign_doc_body_viewer::*t_method)(int, int, int,
	                                                       t_vector_set<t_map_point_2d> const&,
	                                                       std::map<int, int> const&)>
	class t_object_height_notification
	{
	public:
		t_object_height_notification(int map_id, int object_id, int level,
		                             t_vector_set<t_map_point_2d> const& points,
		                             std::map<int, int> const& height_changes)
			: m_map_id(map_id), m_object_id(object_id), m_level(level), m_points(points), m_height_changes(height_changes)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const;

	private:
		int                                 m_map_id;
		int                                 m_object_id;
		int                                 m_level;
		t_vector_set<t_map_point_2d> const& m_points;
		std::map<int, int> const&           m_height_changes;
	};

	template <void (t_campaign_doc_body_viewer::*t_method)(int, int, int,
	                                                       t_vector_set<t_map_point_2d> const&,
	                                                       std::map<int, int> const&)>
	void t_object_height_notification<t_method>::operator()(t_campaign_doc_body_viewer* viewer) const
	{
		(viewer->*t_method)(m_map_id, m_object_id, m_level, m_points, m_height_changes);
	}

	typedef t_map_notification<&t_campaign_doc_body_viewer::on_map_properties_changed> t_on_map_properties_changed;
	typedef t_map_notification<&t_campaign_doc_body_viewer::on_multiple_adv_objects_removed> t_on_multiple_adv_objects_removed;
	typedef t_map_notification<&t_campaign_doc_body_viewer::on_num_levels_changed> t_on_num_levels_changed;

	typedef t_object_notification<&t_campaign_doc_body_viewer::on_moving_adv_object> t_on_moving_adv_object;
	typedef t_object_notification<&t_campaign_doc_body_viewer::on_adv_object_moved> t_on_adv_object_moved;
	typedef t_object_notification<&t_campaign_doc_body_viewer::on_adv_object_placed> t_on_adv_object_placed;
	typedef t_object_notification<&t_campaign_doc_body_viewer::on_removing_adv_object> t_on_removing_adv_object;

	typedef t_object_height_notification<&t_campaign_doc_body_viewer::on_adv_object_moved> t_on_adv_object_moved_with_heights;
	typedef t_object_height_notification<&t_campaign_doc_body_viewer::on_adv_object_placed> t_on_adv_object_placed_with_heights;

	class t_on_terrain_changed
	{
	public:
		t_on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points)
			: m_map_id(map_id), m_level(level), m_points(points)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_terrain_changed(m_map_id, m_level, m_points);
		}

	private:
		int                                 m_map_id;
		int                                 m_level;
		t_vector_set<t_map_point_2d> const& m_points;
	};

	class t_on_terrain_changed_with_heights
	{
	public:
		t_on_terrain_changed_with_heights(int map_id, int level,
		                                  t_vector_set<t_map_point_2d> const& points,
		                                  std::map<int, int> const& height_changes)
			: m_map_id(map_id), m_level(level), m_points(points), m_height_changes(height_changes)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_terrain_changed(m_map_id, m_level, m_points, m_height_changes);
		}

	private:
		int                                 m_map_id;
		int                                 m_level;
		t_vector_set<t_map_point_2d> const& m_points;
		std::map<int, int> const&           m_height_changes;
	};

	class t_on_removing_multiple_adv_objects
	{
	public:
		t_on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids)
			: m_map_id(map_id), m_object_ids(object_ids)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_removing_multiple_adv_objects(m_map_id, m_object_ids);
		}

	private:
		int                      m_map_id;
		t_vector_set<int> const& m_object_ids;
	};

	class t_on_obstacle_area_changed
	{
	public:
		t_on_obstacle_area_changed(int map_id)
			: m_map_id(map_id)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_obstacle_area_changed(m_map_id);
		}

	private:
		int m_map_id;
	};

	class t_on_multiple_adv_objects_placed
	{
	public:
		t_on_multiple_adv_objects_placed(int map_id,
		                                 t_vector_set<int> const& object_ids,
		                                 std::vector<t_vector_set<t_map_point_2d> > const& points,
		                                 std::map<int, int> const& height_changes)
			: m_height_changes(height_changes), m_points(points), m_map_id(map_id), m_object_ids(object_ids)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_multiple_adv_objects_placed(m_map_id, m_object_ids, m_points, m_height_changes);
		}

	private:
		std::map<int, int> const&                         m_height_changes;
		std::vector<t_vector_set<t_map_point_2d> > const& m_points;
		int                                               m_map_id;
		t_vector_set<int> const&                          m_object_ids;
	};

	class t_on_rock_terrain_changed
	{
	public:
		t_on_rock_terrain_changed(int map_id, int level,
		                          t_vector_set<t_map_point_2d> const& points,
		                          t_vector_set<int> const& object_ids)
			: m_map_id(map_id), m_level(level), m_points(points), m_object_ids(object_ids)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_rock_terrain_changed(m_map_id, m_level, m_points, m_object_ids);
		}

	private:
		int                                 m_map_id;
		int                                 m_level;
		t_vector_set<t_map_point_2d> const& m_points;
		t_vector_set<int> const&            m_object_ids;
	};

	class t_on_adv_object_removed
	{
	public:
		t_on_adv_object_removed(int map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos)
			: m_map_id(map_id), m_object(object), m_pos(pos)
		{
		}

		void operator()(t_campaign_doc_body_viewer* viewer) const
		{
			viewer->on_adv_object_removed(m_map_id, m_object, m_pos);
		}

	private:
		int                         m_map_id;
		t_editor_adv_object const&  m_object;
		t_level_map_point_2d const& m_pos;
	};
}

class t_campaign_doc_body::t_impl
{
public:
	t_impl(t_campaign_doc_body& body, t_campaign_doc& document, t_editor_campaign& campaign);

	void apply_height_map(int map_id, int level, std::map<t_map_point_2d, int> const& heights,
	                      t_vector_set<t_map_point_2d>& points, std::map<int, int>& height_changes);
	void place_object_callback(t_place_object_callback_params& params, int map_id, t_editor_adventure_map& map);
	void update_transitions(int map_id, int level, t_vector_set<t_map_point_2d>& points);

	void set_modified()
	{
		m_modified = true;
		m_document.SetModifiedFlag();
	}

	t_campaign_doc_body&                     m_body;
	t_campaign_doc&                          m_document;
	t_editor_campaign&                       m_campaign;
	bool                                     m_changing;
	bool                                     m_modified;
	t_owned_ptr<t_editor_adventure_map>       m_previous_map;
	t_vector_set<t_campaign_doc_body_viewer*> m_viewers;
}; // SIZE(t_campaign_doc_body::t_impl, 0x24)

VA(0x00464360, 0x34)
t_campaign_doc_body::t_impl::t_impl(t_campaign_doc_body& body, t_campaign_doc& document, t_editor_campaign& campaign)
	: m_body(body), m_document(document), m_campaign(campaign), m_changing(false), m_modified(false)
{
}

// Up to four tiles share each changed corner. The viewers want all of those tiles.
VA(0x004643a0, 0x36e)
void t_campaign_doc_body::t_impl::apply_height_map(int map_id, int level, std::map<t_map_point_2d, int> const& heights,
                                                   t_vector_set<t_map_point_2d>& points, std::map<int, int>& height_changes)
{
	t_editor_adventure_map& map = m_campaign.get_map(map_id);
	t_abstract_adventure_map::t_apply_height_map_result result;

	map.apply_height_map(level, heights).swap(result);
	if (result.points.empty())
	{
		points.clear();
		height_changes.clear();
		return;
	}

	t_vector_set<t_map_point_2d> tiles;

	for (t_vector_set<t_map_point_2d>::const_iterator end = result.points.end(), it = result.points.begin(); it != end; ++it)
	{
		t_map_point_2d point = *it;

		if (map.is_valid(point))
			tiles.insert(point);
		--point.row;
		if (map.is_valid(point))
			tiles.insert(point);
		--point.column;
		if (map.is_valid(point))
			tiles.insert(point);
		++point.row;
		if (map.is_valid(point))
			tiles.insert(point);
	}
	tiles.swap(points);
	result.height_changes.swap(height_changes);
}

VA(0x00464710, 0x4c)
void t_campaign_doc_body::t_impl::place_object_callback(t_place_object_callback_params& params, int map_id,
                                                        t_editor_adventure_map& map)
{
	if (!params.height_map.empty())
		apply_height_map(map_id, params.pos.level, params.height_map, params.points, params.height_changes);
	params.object_id = place_map_object(map, params.object, params.pos);
}

// Evidence: the area is gone before the viewers hear of the change. It was no function's: VC6
// copies none that has objects to destroy into one that has no others.
VA(0x00464760, 0x29a)
void t_campaign_doc_body::t_impl::update_transitions(int map_id, int level, t_vector_set<t_map_point_2d>& points)
{
	t_editor_adventure_map& map = m_campaign.get_map(map_id);

	{
		t_vector_set<t_map_point_2d> area;

		with_neighbors(map, points).swap(area);
		t_transition_calculator calculator;

		for (t_vector_set<t_map_point_2d>::const_iterator end = area.end(), it = area.begin(); it != end; ++it)
		{
			t_level_map_point_2d point(*it, level);

			if (calculator.set_transitions(map, point))
				points.insert(point);
		}
	}
	if (!points.empty())
	{
		set_modified();
		notify(m_viewers, t_on_terrain_changed(map_id, level, points));
	}
}

inline t_campaign_doc& t_campaign_doc_body::get_document() const
{
	return m_impl->m_document;
}

BEGIN_MESSAGE_MAP(t_campaign_doc_body, CCmdTarget)
	ON_COMMAND(ID_EDIT_REDO, on_edit_redo)
	ON_COMMAND(ID_EDIT_UNDO, on_edit_undo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_REDO, on_update_edit_redo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_UNDO, on_update_edit_undo)
END_MESSAGE_MAP()

inline t_campaign_doc_body::t_campaign_doc_body(t_campaign_doc& document, t_editor_campaign& campaign)
	: m_impl(new t_impl(*this, document, campaign))
{
}

VA(0x00464a50, 0x140)
t_campaign_doc_body::~t_campaign_doc_body()
{
	notify(m_impl->m_viewers, t_notification(&t_campaign_doc_body_viewer::on_closing));
}

VA(0x00464b90, 0x68)
void t_campaign_doc_body::add_viewer(t_campaign_doc_body_viewer& viewer)
{
	t_impl& impl = *m_impl;

	impl.m_viewers.insert(&viewer);
}

VA(0x00464c00, 0x1a5)
void t_campaign_doc_body::apply_height_map(int map_id, int level, std::map<t_map_point_2d, int> const& height_map)
{
	t_impl& impl = *m_impl;
	t_vector_set<t_map_point_2d> points;
	std::map<int, int> height_changes;

	impl.apply_height_map(map_id, level, height_map, points, height_changes);
	if (points.empty())
		return;
	impl.set_modified();
	notify(impl.m_viewers, t_on_terrain_changed_with_heights(map_id, level, points, height_changes));
}

VA(0x00464ec0, 0x9e)
void t_campaign_doc_body::begin_change(int map_id)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	impl.m_previous_map.reset(new t_editor_adventure_map(map));
	impl.m_changing = true;
	impl.m_modified = false;
	if (t_map_window::get_mode() == k_map_window_obstacles && map.has_previous_obstacle_area())
		map.erase_previous_obstacle_area();
}

// An object may overlap the rock with its passable cells unless all its cells are passable.
VA(0x00464f60, 0x12c)
bool t_campaign_doc_body::can_place_object(int map_id, t_editor_adv_object const& object,
                                           t_level_map_point_2d const& pos) const
{
	t_editor_adventure_map const& map = m_impl->m_campaign.get_map(map_id);
	t_footprint const& footprint = object.get_footprint();
	bool blocks = footprint.are_any_cells_impassable();
	t_map_point_2d size = footprint.get_size();
	t_map_point_2d cell;

	for (cell.column = 0; cell.column < size.column; ++cell.column)
	{
		for (cell.row = 0; cell.row < size.row; ++cell.row)
		{
			t_level_map_point_2d point(pos + cell, pos.level);

			if (map.is_valid(static_cast<t_map_point_2d const&>(point))
			    && map.get_tile(point).get_rock_terrain_type() != k_rock_none)
			{
				if (!blocks || footprint.is_cell_impassable(cell))
					return false;
			}
		}
	}
	return true;
}

VA(0x00465090, 0x1c9)
void t_campaign_doc_body::edit_map_properties(CWnd* parent, int map_id)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_editor_adventure_map copy(map);
	t_internal_edit_context context(impl.m_campaign, map_id);

	if (edit_map_properties(parent, copy, context))
	{
		save_undo_state(map_id, map);
		map = copy;
		impl.set_modified();
		notify(m_impl->m_viewers, t_on_map_properties_changed(map_id));
	}
}

VA(0x004653c0, 0x2ba)
void t_campaign_doc_body::edit_object(CWnd* parent, int map_id, int object_id)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_editor_adventure_map const& const_map = map;
	std::auto_ptr<t_abstract_adv_object> copy = const_map.get_editor_object(object_id).clone();
	std::auto_ptr<t_editor_adv_object> object(dynamic_cast<t_editor_adv_object*>(copy.release()));
	t_internal_edit_context context(impl.m_campaign, map_id);

	if (edit_adv_object(parent, *object, context))
	{
		notify(impl.m_viewers, t_on_moving_adv_object(map_id, object_id));
		save_undo_state(map_id, map);
		replace_object(map, object_id, object);
		impl.set_modified();
		notify(impl.m_viewers, t_on_adv_object_moved(map_id, object_id));
	}
}

VA(0x00465680, 0x6c)
void t_campaign_doc_body::end_change(int map_id)
{
	t_impl& impl = *m_impl;
	t_owned_ptr<t_editor_adventure_map> previous(impl.m_previous_map.release());

	impl.m_changing = false;
	if (impl.m_modified)
		save_undo_state(map_id, *previous);
}

VA(0x004656f0, 0x240)
void t_campaign_doc_body::erase_objects(int map_id, int level, t_vector_set<t_map_point_2d> const& points)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_vector_set<int> ids;

	get_objects(map, level, points).swap(ids);
	if (ids.empty())
		return;
	notify(impl.m_viewers, t_on_removing_multiple_adv_objects(map_id, ids));
	remove_map_objects(map, ids);
	impl.set_modified();
	notify(impl.m_viewers, t_on_multiple_adv_objects_removed(map_id));
}

VA(0x00465930, 0xa0)
void t_campaign_doc_body::erase_obstacle_areas()
{
	t_impl& impl = *m_impl;
	bool saved = false;
	int count = impl.m_campaign.get_map_count();

	for (int i = 0; i < count; ++i)
	{
		int map_id = impl.m_campaign.get_map_id(i);
		t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

		if (map.has_obstacle_area())
		{
			if (!saved)
			{
				save_undo_state();
				impl.set_modified();
				saved = true;
			}
			map.erase_obstacle_area();
			notify(impl.m_viewers, t_on_obstacle_area_changed(map_id));
		}
	}
}

VA(0x004659d0, 0x7)
t_editor_campaign const& t_campaign_doc_body::get_campaign() const
{
	return m_impl->m_campaign;
}

VA(0x004659e0, 0x89)
void t_campaign_doc_body::move_object(int map_id, int object_id, t_level_map_point_2d const& pos)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	notify(impl.m_viewers, t_on_moving_adv_object(map_id, object_id));
	save_undo_state(map_id, map);
	map.move_object(object_id, pos);
	update_boat(map, object_id);
	impl.set_modified();
	notify(impl.m_viewers, t_on_adv_object_moved(map_id, object_id));
}

VA(0x00465a70, 0x2f9)
void t_campaign_doc_body::move_object(int map_id, int object_id, t_level_map_point_2d const& pos,
                                      int level, std::map<t_map_point_2d, int> const& height_map)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	notify(impl.m_viewers, t_on_moving_adv_object(map_id, object_id));
	save_undo_state(map_id, map);
	t_vector_set<t_map_point_2d> points;
	std::map<int, int> height_changes;

	impl.apply_height_map(map_id, level, height_map, points, height_changes);
	map.move_object(object_id, pos);
	update_boat(map, object_id);
	impl.set_modified();
	if (points.empty())
		notify(impl.m_viewers, t_on_adv_object_moved(map_id, object_id));
	else
		notify(impl.m_viewers, t_on_adv_object_moved_with_heights(map_id, object_id, level, points, height_changes));
}

VA(0x00465d70, 0x24f)
void t_campaign_doc_body::paint_obstacle_area(int map_id, t_obstacle_paint_brush const* brush, bool erase, int level,
                                              t_vector_set<t_map_point_2d> const& points)
{
	if (get_installed_expansion() < k_winds_of_war || brush == NULL)
		return;
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_vector_set<t_map_point_2d> changed;
	bool in_area = !erase;

	for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), it = points.begin(); it != end; ++it)
	{
		if (!map.is_valid(*it))
			continue;
		t_level_map_point_2d point(*it, level);

		if (map.is_in_obstacle_area(point) != in_area)
		{
			map.set_in_obstacle_area(point, in_area);
			changed.insert(*it);
		}
	}
	if (!changed.empty())
	{
		impl.set_modified();
		notify(impl.m_viewers, t_on_obstacle_area_changed(map_id));
	}
}

// With no new area selected, paint the last one again, removing its old obstacles first.
//
// FLAGGED FOR CLEANUP (accepted for 100%): the two statements of t_impl::set_modified, for the
// inliner alone. With the call the function lacks 14 to 54 of its cost. See
// docs/cleanup/levers.editor.md.
VA(0x00465fc0, 0x468)
void t_campaign_doc_body::paint_obstacles(t_map_window& window, int map_id, t_obstacle_paint_brush const& brush)
{
	if (get_installed_expansion() < k_winds_of_war)
		return;
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	save_undo_state(map_id, map);
	impl.m_modified = true;
	impl.m_document.SetModifiedFlag();
	if (map.has_obstacle_area())
	{
		map.keep_obstacle_area();
		notify(impl.m_viewers, t_on_obstacle_area_changed(map_id));
	}
	else
	{
		t_vector_set<int> old_ids(map.get_recorded_obstacles());

		if (old_ids.size() != 0)
		{
			notify(impl.m_viewers, t_on_removing_multiple_adv_objects(map_id, old_ids));
			remove_map_objects(map, old_ids);
			notify(impl.m_viewers, t_on_multiple_adv_objects_removed(map_id));
		}
	}
	t_vector_set<int> object_ids;
	std::vector<t_vector_set<t_map_point_2d> > points;
	std::map<int, int> height_changes;
	t_handler_1<t_place_object_callback_params&> place =
		t_handler_1<t_place_object_callback_params&>(add_2nd_argument(
			add_3rd_argument<t_place_object_callback_params&, int, t_editor_adventure_map&>(
				bound_handler(impl, &t_impl::place_object_callback), map),
			map_id));

	if (!brush.paint(window, map, object_ids, points, height_changes, place))
		AfxMessageBox(k_failed_to_paint_obstacles_warning.c_str(), MB_ICONEXCLAMATION);
	notify(impl.m_viewers, t_on_multiple_adv_objects_placed(map_id, object_ids, points, height_changes));
}

VA(0x00466450, 0x16b)
void t_campaign_doc_body::paint_road(int map_id, t_road_type type, int level, t_vector_set<t_map_point_2d> const& points)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_editor_adventure_map const& const_map = map;
	t_vector_set<t_map_point_2d> changed;

	for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), it = points.begin(); it != end; ++it)
	{
		if (!map.is_valid(*it))
			continue;
		t_abstract_adventure_tile const& tile = const_map.get_tile(t_level_map_point_2d(*it, level));

		if (type != tile.get_road_type())
		{
			t_abstract_adventure_tile& changed_tile = map.get_tile(t_level_map_point_2d(*it, level));

			changed_tile.set_road_type(type);
			changed.insert(*it);
		}
	}
	if (!changed.empty())
		impl.update_transitions(map_id, level, changed);
}

// Work on a copy so that the viewers can still find the objects that the rock will cover.
//
// Evidence: the area is gone before the last test. With the loop in a function the registers
// and the frame are others.
VA(0x004665c0, 0x5d0)
void t_campaign_doc_body::paint_rock_terrain(int map_id, t_rock_terrain_type type, int level,
                                             t_vector_set<t_map_point_2d> const& points)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_editor_adventure_map copy(map);
	t_vector_set<int> removed;

	if (type != k_rock_none)
	{
		get_objects(copy, level, points).swap(removed);
		remove_map_objects(copy, removed);
	}

	t_vector_set<t_map_point_2d> changed;
	t_editor_adventure_map const& const_copy = copy;

	for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), it = points.begin(); it != end; ++it)
	{
		if (copy.is_valid(*it) && type != const_copy.get_tile(t_level_map_point_2d(*it, level)).get_rock_terrain_type())
		{
			copy.get_tile(t_level_map_point_2d(*it, level)).set_rock_terrain_type(type);
			changed.insert(*it);
		}
	}

	t_vector_set<int> added;

	{
		t_vector_set<t_map_point_2d> area;

		with_neighbors(copy, changed).swap(area);
		for (t_vector_set<t_map_point_2d>::const_iterator end = area.end(), it = area.begin(); it != end; ++it)
		{
			int added_id;
			int removed_id;
			t_level_map_point_2d point(*it, level);

			if (update_rock_terrain(copy, point, added_id, removed_id))
				changed.insert(point);
			if (added_id != k_no_object)
				added.insert(added_id);
			if (removed_id != k_no_object)
				removed.insert(removed_id);
		}
	}
	if (changed.size() != 0 || added.size() != 0 || removed.size() != 0)
	{
		if (removed.size() != 0)
			notify(impl.m_viewers, t_on_removing_multiple_adv_objects(map_id, removed));
		map = copy;
		impl.set_modified();
		notify(impl.m_viewers, t_on_rock_terrain_changed(map_id, level, changed, added));
	}
}

VA(0x00466b90, 0x181)
void t_campaign_doc_body::paint_terrain(int map_id, t_terrain_type type, int subtype, int level,
                                        t_vector_set<t_map_point_2d> const& points)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);
	t_editor_adventure_map const& const_map = map;
	t_vector_set<t_map_point_2d> changed;

	for (t_vector_set<t_map_point_2d>::const_iterator end = points.end(), it = points.begin(); it != end; ++it)
	{
		if (!map.is_valid(*it))
			continue;
		t_abstract_adventure_tile const& tile = const_map.get_tile(t_level_map_point_2d(*it, level));

		if (type != tile.get_terrain() || subtype != tile.get_terrain_subtype())
		{
			t_abstract_adventure_tile& changed_tile = map.get_tile(t_level_map_point_2d(*it, level));

			changed_tile.set_terrain(type);
			changed_tile.set_terrain_subtype(subtype);
			changed.insert(*it);
		}
	}
	if (!changed.empty())
		impl.update_transitions(map_id, level, changed);
}

VA(0x00466d20, 0x16d)
int t_campaign_doc_body::place_object(int map_id, std::auto_ptr<t_editor_adv_object> object,
                                      t_level_map_point_2d const& pos)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	if (!impl.m_changing)
		save_undo_state(map_id, map);
	int object_id = place_map_object(map, object, pos);

	impl.set_modified();
	notify(impl.m_viewers, t_on_adv_object_placed(map_id, object_id));
	return object_id;
}

VA(0x00466e90, 0x267)
int t_campaign_doc_body::place_object(int map_id, std::auto_ptr<t_editor_adv_object> object,
                                      t_level_map_point_2d const& pos, int level, std::map<t_map_point_2d, int> const& height_map)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	if (!impl.m_changing)
		save_undo_state(map_id, map);
	t_vector_set<t_map_point_2d> points;
	std::map<int, int> height_changes;

	impl.apply_height_map(map_id, level, height_map, points, height_changes);
	int object_id = place_map_object(map, object, pos);

	impl.set_modified();
	if (points.empty())
		notify(impl.m_viewers, t_on_adv_object_placed(map_id, object_id));
	else
		notify(impl.m_viewers, t_on_adv_object_placed_with_heights(map_id, object_id, level, points, height_changes));
	return object_id;
}

VA(0x00467100, 0x1ee)
std::auto_ptr<t_editor_adv_object> t_campaign_doc_body::remove_object(int map_id, int object_id)
{
	t_impl& impl = *m_impl;

	notify(impl.m_viewers, t_on_removing_adv_object(map_id, object_id));
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	if (!impl.m_changing)
		save_undo_state(map_id, map);
	t_level_map_point_2d pos = map.get_object_pos(object_id);
	std::auto_ptr<t_editor_adv_object> object(remove_map_object(map, object_id));

	impl.set_modified();
	notify(impl.m_viewers, t_on_adv_object_removed(map_id, *object, pos));
	return object;
}

VA(0x00467310, 0xeb)
void t_campaign_doc_body::remove_viewer(t_campaign_doc_body_viewer& viewer)
{
	t_vector_set<t_campaign_doc_body_viewer*>& viewers = m_impl->m_viewers;

	viewers.erase(&viewer);
}

VA(0x00467400, 0x17)
void t_campaign_doc_body::save(std::streambuf& stream, std::string const& name)
{
	save_campaign(stream, m_impl->m_campaign, name);
}

VA(0x00467420, 0x353)
void t_campaign_doc_body::set_num_levels(int map_id, int num_levels)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map(map_id);

	if (map.get_num_levels() == num_levels)
		return;
	save_undo_state(map_id, map);
	impl.set_modified();
	bool obstacle_area_changed = false;

	if (num_levels == 1)
	{
		int next;

		for (int id = map.get_first_object_id(); id != k_no_object; id = next)
		{
			t_level_map_point_2d pos = map.get_object_pos(id);

			next = map.get_next_object_id(id);
			if (pos.level == k_map_level_underground)
			{
				notify(impl.m_viewers, t_on_removing_adv_object(map_id, id));
				std::auto_ptr<t_editor_adv_object> object(remove_map_object(map, id));

				notify(impl.m_viewers, t_on_adv_object_removed(map_id, *object, pos));
			}
		}
		if (map.has_obstacle_area())
		{
			t_level_map_point_2d point(0, 0, k_map_level_underground);

			for (point.row = 0; !obstacle_area_changed && point.row < map.get_size(); ++point.row)
			{
				int start = map.get_row_start(point.row);
				int end = map.get_row_end(point.row);

				for (point.column = start; !obstacle_area_changed && point.column < end; ++point.column)
					if (map.is_in_obstacle_area(point))
						obstacle_area_changed = true;
			}
		}
	}
	map.set_num_levels(num_levels);
	notify(impl.m_viewers, t_on_num_levels_changed(map_id));
	if (obstacle_area_changed)
		notify(impl.m_viewers, t_on_obstacle_area_changed(map_id));
}

VA(0x00467780, 0x7a)
void t_campaign_doc_body::on_edit_redo()
{
	t_impl& impl = *m_impl;

	if (!impl.m_changing && can_redo())
	{
		redo();
		notify(impl.m_viewers, t_notification(&t_campaign_doc_body_viewer::on_redo));
		int count = impl.m_campaign.get_map_count();

		for (int i = 0; i < count; ++i)
		{
			int map_id = impl.m_campaign.get_map_id(i);

			if (impl.m_campaign.get_map(map_id).has_obstacle_area())
			{
				t_map_window::set_mode(k_map_window_obstacles);
				break;
			}
		}
	}
}

VA(0x00467800, 0x7a)
void t_campaign_doc_body::on_edit_undo()
{
	t_impl& impl = *m_impl;

	if (!impl.m_changing && can_undo())
	{
		undo();
		notify(impl.m_viewers, t_notification(&t_campaign_doc_body_viewer::on_undo));
		int count = impl.m_campaign.get_map_count();

		for (int i = 0; i < count; ++i)
		{
			int map_id = impl.m_campaign.get_map_id(i);

			if (impl.m_campaign.get_map(map_id).has_obstacle_area())
			{
				t_map_window::set_mode(k_map_window_obstacles);
				break;
			}
		}
	}
}

VA(0x00467880, 0x1c)
void t_campaign_doc_body::on_update_edit_redo(CCmdUI* command)
{
	command->Enable(can_redo());
}

VA(0x004678a0, 0x1c)
void t_campaign_doc_body::on_update_edit_undo(CCmdUI* command)
{
	command->Enable(can_undo());
}

namespace
{
	enum
	{
		k_history_size = 100,
		k_no_saved_position = k_history_size + 1
	};
}

// The map at the current position is in the campaign. Each undo or redo trades it
// with the adjacent map in the history.
//
// After three changes, with the maps A to D in the order of time:
//
//                 in the campaign     history     position
//                        D             A B C          3
//   undo                 C             A B D          2
//   undo                 B             A C D          1
//   redo                 C             A B D          2
//
// So the maps in front of the position are older than the one in the campaign, the others newer. A
// new change removes the newer ones.
class t_single_scenario_campaign_doc_body::t_impl : private t_uncopyable
{
public:
	t_impl(t_single_scenario_campaign_doc_body& body, t_editor_single_scenario_campaign& campaign);

	t_single_scenario_campaign_doc_body& m_body;
	t_editor_single_scenario_campaign&   m_campaign;
	std::deque<t_editor_adventure_map>   m_history;
	unsigned                             m_position;
	unsigned                             m_saved_position;
}; // SIZE(t_single_scenario_campaign_doc_body::t_impl, 0x40)

VA(0x004678c0, 0x46)
t_single_scenario_campaign_doc_body::t_impl::t_impl(t_single_scenario_campaign_doc_body& body,
                                                t_editor_single_scenario_campaign& campaign)
	: m_body(body), m_campaign(campaign), m_position(0), m_saved_position(k_no_saved_position)
{
}

inline t_single_scenario_campaign_doc_body::t_single_scenario_campaign_doc_body(
	t_campaign_doc& document, t_editor_single_scenario_campaign& campaign)
	: t_campaign_doc_body(document, campaign), m_impl(new t_impl(*this, campaign))
{
}

VA(0x00467930, 0x1e8)
t_single_scenario_campaign_doc_body::~t_single_scenario_campaign_doc_body()
{
}

void t_single_scenario_campaign_doc_body::accept(t_campaign_doc_body_visitor& visitor)
{
	visitor.visit(*this);
}

void t_single_scenario_campaign_doc_body::accept(t_campaign_doc_body_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00467b20, 0x55)
void t_single_scenario_campaign_doc_body::export_text(std::ostream& stream) const
{
	t_text_tag tag = make_text_tag(k_single_tag);

	write_text_tag(stream, make_text_tag(k_begin_tag, tag));
	m_impl->m_campaign.get_map().export_text(stream, tag);
	write_text_tag(stream, make_text_tag(k_end_tag, tag));
}

VA(0x00467b80, 0x105)
void t_single_scenario_campaign_doc_body::import_text(std::istream& stream)
{
	try
	{
		t_editor_adventure_map& map = m_impl->m_campaign.get_map();
		t_editor_adventure_map copy(map);
		t_text_tag tag = make_text_tag(k_single_tag);

		read_text_tag(stream, make_text_tag(k_begin_tag, tag));
		copy.import_text(stream, tag);
		read_text_tag(stream, make_text_tag(k_end_tag, tag));
		save_undo_state(k_only_map, map);
		map = copy;
		get_document().SetModifiedFlag();
	}
	catch (t_import_text_error const&)
	{
		throw new t_text_file_import_failure();
	}
}

VA(0x00467c90, 0x4e)
void t_single_scenario_campaign_doc_body::save(std::streambuf& stream, std::string const& name)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map& map = impl.m_campaign.get_map();

	if (!map.is_map_name_set())
	{
		save_undo_state(k_only_map, map);
		map.set_map_name(name);
	}
	t_campaign_doc_body::save(stream, name);
	impl.m_saved_position = k_no_saved_position;
}

VA(0x00467ce0, 0x10)
bool t_single_scenario_campaign_doc_body::can_redo() const
{
	return m_impl->m_position < m_impl->m_history.size();
}

VA(0x00467cf0, 0xd)
bool t_single_scenario_campaign_doc_body::can_undo() const
{
	return m_impl->m_position > 0;
}

VA(0x00467d00, 0x17)
bool t_single_scenario_campaign_doc_body::edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
                                                              t_edit_script_context_info const& context)
{
	return edit_adventure_map(parent, adventure_map, context, false);
}

VA(0x00467d20, 0xe8)
void t_single_scenario_campaign_doc_body::redo()
{
	t_campaign_doc& document = get_document();
	t_impl& impl = *m_impl;

	if (!document.IsModified())
	{
		impl.m_saved_position = impl.m_position;
		document.SetModifiedFlag();
	}
	std::swap(impl.m_campaign.get_map(), impl.m_history[impl.m_position++]);
	if (impl.m_position == impl.m_saved_position)
	{
		impl.m_saved_position = k_no_saved_position;
		document.SetModifiedFlag(FALSE);
	}
}

VA(0x00467e10, 0x12)
void t_single_scenario_campaign_doc_body::save_undo_state()
{
	save_undo_state(k_only_map, m_impl->m_campaign.get_map());
}

VA(0x00467e30, 0x41b)
void t_single_scenario_campaign_doc_body::save_undo_state(int map_id, t_editor_adventure_map const& adventure_map)
{
	t_impl& impl = *m_impl;

	if (impl.m_history.size() > impl.m_position)
	{
		impl.m_history.erase(impl.m_history.begin() + impl.m_position, impl.m_history.end());
		if (impl.m_saved_position >= impl.m_position)
			impl.m_saved_position = k_no_saved_position;
	}
	if (impl.m_history.size() >= k_history_size)
	{
		impl.m_history.pop_front();
		--impl.m_position;
		if (impl.m_saved_position == 0)
			impl.m_saved_position = k_no_saved_position;
		else
			--impl.m_saved_position;
	}
	impl.m_history.push_back(adventure_map);
	impl.m_position = impl.m_history.size();
}

VA(0x00468250, 0xe8)
void t_single_scenario_campaign_doc_body::undo()
{
	t_campaign_doc& document = get_document();
	t_impl& impl = *m_impl;

	if (!document.IsModified())
	{
		impl.m_saved_position = impl.m_position;
		document.SetModifiedFlag();
	}
	std::swap(impl.m_campaign.get_map(), impl.m_history[--impl.m_position]);
	if (impl.m_position == impl.m_saved_position)
	{
		impl.m_saved_position = k_no_saved_position;
		document.SetModifiedFlag(FALSE);
	}
}

namespace
{
	template <void (t_multi_scenario_campaign_doc_body_viewer::*t_method)(int)>
	class t_campaign_notification
	{
	public:
		t_campaign_notification(int map_id)
			: m_map_id(map_id)
		{
		}

		void operator()(t_multi_scenario_campaign_doc_body_viewer* viewer) const;

	private:
		int m_map_id;
	};

	template <void (t_multi_scenario_campaign_doc_body_viewer::*t_method)(int)>
	void t_campaign_notification<t_method>::operator()(t_multi_scenario_campaign_doc_body_viewer* viewer) const
	{
		(viewer->*t_method)(m_map_id);
	}

	template <void (t_multi_scenario_campaign_doc_body_viewer::*t_method)(int, int, int)>
	class t_move_map_notification
	{
	public:
		t_move_map_notification(int map_id, int old_position, int new_position)
			: m_map_id(map_id), m_old_position(old_position), m_new_position(new_position)
		{
		}

		void operator()(t_multi_scenario_campaign_doc_body_viewer* viewer) const;

	private:
		int m_map_id;
		int m_old_position;
		int m_new_position;
	};

	template <void (t_multi_scenario_campaign_doc_body_viewer::*t_method)(int, int, int)>
	void t_move_map_notification<t_method>::operator()(t_multi_scenario_campaign_doc_body_viewer* viewer) const
	{
		(viewer->*t_method)(m_map_id, m_old_position, m_new_position);
	}

	typedef t_campaign_notification<&t_multi_scenario_campaign_doc_body_viewer::on_map_inserted> t_on_map_inserted;
	typedef t_campaign_notification<&t_multi_scenario_campaign_doc_body_viewer::on_removing_map> t_on_removing_map;
	typedef t_move_map_notification<&t_multi_scenario_campaign_doc_body_viewer::on_map_moved> t_on_map_moved;
	typedef t_move_map_notification<&t_multi_scenario_campaign_doc_body_viewer::on_moving_map> t_on_moving_map;
	typedef t_campaign_notification<&t_multi_scenario_campaign_doc_body_viewer::on_map_properties_changed>
		t_on_campaign_map_properties_changed;

	// An entry in the history is an action to undo a change. Before the action is
	// carried out it creates its inverse, which takes its place in the history.
	class t_multi_scenario_body_impl
	{
	public:
		t_multi_scenario_body_impl(t_multi_scenario_campaign_doc_body& body, t_editor_multi_scenario_campaign& campaign);

		class t_action : private t_uncopyable
		{
		public:
			VA(0x00468340, 0x7)
			virtual ~t_action()
			{
			}
			virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const = 0;
			virtual void perform(t_multi_scenario_body_impl& impl) const = 0;
		};

		class t_insert_map_action;
		class t_remove_map_action;
		class t_multi_action;
		class t_move_map_action;
		class t_replace_map_action;
		class t_set_description_action;
		class t_set_name_action;
		class t_set_carryin_action;
		class t_set_carryout_action;
		class t_set_position_choice_action;

		bool prompt_for_export(int map_id, std::string& path) const;
		bool prompt_for_import(std::string& path) const
		{
			std::string filter_name;
			std::string extension;

			get_file_filter(m_body.get_document(), filter_name, extension);
			return prompt_for_file_name(std::string(), filter_name, extension, true, path);
		}

		void execute(t_action const& action)
		{
			std::auto_ptr<t_action> inverse(action.get_inverse(*this));

			action.perform(*this);
			add_undo_action(inverse);
		}

		void add_undo_action(std::auto_ptr<t_action> action);
		void insert_map(t_editor_adventure_map const& map, int position, int map_id);
		void move_map(int map_id, int position);
		void redo();
		void remove_map(int map_id);
		void save_undo_state();
		void undo();

		t_multi_scenario_campaign_doc_body&                     m_body;
		t_editor_multi_scenario_campaign&                       m_campaign;
		std::deque<t_shared_ptr<t_action> >                     m_history;
		unsigned                                              m_position;
		unsigned                                              m_saved_position;
		t_vector_set<t_multi_scenario_campaign_doc_body_viewer*> m_viewers;
	}; // SIZE(t_multi_scenario_body_impl, 0x50)

	class t_multi_scenario_body_impl::t_insert_map_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_insert_map_action(t_editor_adventure_map const& map, int position, int map_id);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		t_editor_adventure_map m_map;
		int                    m_position;
		int                    m_map_id;
	};

	class t_multi_scenario_body_impl::t_remove_map_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_remove_map_action(int map_id);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		int m_map_id;
	};

	class t_multi_scenario_body_impl::t_multi_action : public t_multi_scenario_body_impl::t_action
	{
		typedef std::vector<t_shared_ptr<t_action> > t_action_list;

	public:
		void add(std::auto_ptr<t_action> action);
		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		t_action_list m_actions;
	};

	class t_multi_scenario_body_impl::t_move_map_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_move_map_action(int map_id, int position);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		int m_map_id;
		int m_position;
	};

	class t_multi_scenario_body_impl::t_replace_map_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_replace_map_action(int map_id, t_editor_adventure_map const& map);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		int                    m_map_id;
		t_editor_adventure_map m_map;
	};

	class t_multi_scenario_body_impl::t_set_description_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_set_description_action(std::string const& description);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		std::string m_description;
	};

	class t_multi_scenario_body_impl::t_set_name_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_set_name_action(std::string const& name, bool is_set);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		std::string m_name;
		bool        m_is_set;
	};

	class t_multi_scenario_body_impl::t_set_carryin_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_set_carryin_action(bool has_carryin, t_string_vector const& campaigns);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		t_string_vector m_campaigns;
		bool            m_has_carryin;
	};

	class t_multi_scenario_body_impl::t_set_carryout_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_set_carryout_action(bool has_carryout);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		bool m_has_carryout;
	};

	class t_multi_scenario_body_impl::t_set_position_choice_action : public t_multi_scenario_body_impl::t_action
	{
	public:
		t_set_position_choice_action(t_campaign_position_choice const& choice);

		virtual std::auto_ptr<t_action> get_inverse(t_multi_scenario_body_impl& impl) const;
		virtual void perform(t_multi_scenario_body_impl& impl) const;

	private:
		t_campaign_position_choice m_choice;
	};

	t_multi_scenario_body_impl::t_insert_map_action::t_insert_map_action(t_editor_adventure_map const& map, int position, int map_id)
		: m_map(map), m_position(position), m_map_id(map_id)
	{
	}

	VA(0x004683e0, 0x61)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_insert_map_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_remove_map_action(m_map_id));

		return result;
	}

	VA(0x00468450, 0x2f)
	void t_multi_scenario_body_impl::t_insert_map_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.insert_map(m_map, m_position, m_map_id);
	}

	t_multi_scenario_body_impl::t_remove_map_action::t_remove_map_action(int map_id)
		: m_map_id(map_id)
	{
	}

	VA(0x00468480, 0xaa)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_remove_map_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		t_editor_adventure_map& map = impl.m_campaign.get_map(m_map_id);
		int position = impl.m_campaign.get_map_position(m_map_id);

		std::auto_ptr<t_action> result(new t_insert_map_action(map, position, m_map_id));

		return result;
	}

	VA(0x00468530, 0x38)
	void t_multi_scenario_body_impl::t_remove_map_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.remove_map(m_map_id);
	}

	VA(0x00468570, 0xba)
	void t_multi_scenario_body_impl::t_multi_action::add(std::auto_ptr<t_action> action)
	{
		m_actions.push_back(action);
	}

	VA(0x00468630, 0x244)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_multi_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		t_action_list inverse;
		int           count = m_actions.size();

		inverse.reserve(count);
		for (t_action_list::const_reverse_iterator end = m_actions.rend(), it = m_actions.rbegin(); it != end; ++it)
			inverse.push_back((*it)->get_inverse(impl));
		t_owned_ptr<t_multi_action> action(new t_multi_action);

		action->m_actions.swap(inverse);
		std::auto_ptr<t_action> result(action.release());

		return result;
	}

	VA(0x00468910, 0x27)
	void t_multi_scenario_body_impl::t_multi_action::perform(t_multi_scenario_body_impl& impl) const
	{
		for (t_action_list::const_iterator end = m_actions.end(), it = m_actions.begin(); it != end; ++it)
			(*it)->perform(impl);
	}

	t_multi_scenario_body_impl::t_move_map_action::t_move_map_action(int map_id, int position)
		: m_map_id(map_id), m_position(position)
	{
	}

	VA(0x00468960, 0x78)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_move_map_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		int position = impl.m_campaign.get_map_position(m_map_id);

		std::auto_ptr<t_action> result(new t_move_map_action(m_map_id, position));

		return result;
	}

	VA(0x004689e0, 0x69)
	void t_multi_scenario_body_impl::t_move_map_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.move_map(m_map_id, m_position);
	}

	t_multi_scenario_body_impl::t_replace_map_action::t_replace_map_action(int map_id, t_editor_adventure_map const& map)
		: m_map_id(map_id), m_map(map)
	{
	}

	VA(0x00468ac0, 0x95)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_replace_map_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_replace_map_action(m_map_id, impl.m_campaign.get_map(m_map_id)));

		return result;
	}

	VA(0x00468b60, 0x20)
	void t_multi_scenario_body_impl::t_replace_map_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.m_campaign.get_map(m_map_id) = m_map;
	}

	t_multi_scenario_body_impl::t_set_description_action::t_set_description_action(std::string const& description)
		: m_description(description)
	{
	}

	VA(0x00468ba0, 0x9c)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_set_description_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_set_description_action(impl.m_campaign.get_description()));

		return result;
	}

	VA(0x00468c40, 0x13)
	void t_multi_scenario_body_impl::t_set_description_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.m_campaign.set_description(m_description);
	}

	t_multi_scenario_body_impl::t_set_name_action::t_set_name_action(std::string const& name, bool is_set)
		: m_name(name), m_is_set(is_set)
	{
	}

	VA(0x00468cb0, 0xad)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_set_name_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_set_name_action(impl.m_campaign.get_name(), impl.m_campaign.is_name_set()));

		return result;
	}

	VA(0x00468d60, 0x17)
	void t_multi_scenario_body_impl::t_set_name_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.m_campaign.set_name(m_name, m_is_set);
	}

	// Evidence: The vector copy reaches VC6's inline depth limit in this out-of-class constructor.
	// It emits char_traits<char>::assign (0x468d80) before the deleting destructor and
	// string::_Nullstr (0x46d610) after rfind.
	t_multi_scenario_body_impl::t_set_carryin_action::t_set_carryin_action(
		bool has_carryin, t_string_vector const& campaigns)
		: m_campaigns(campaigns), m_has_carryin(has_carryin)
	{
	}

	VA(0x00468e20, 0xd9)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_set_carryin_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(
			new t_set_carryin_action(impl.m_campaign.has_carryin(), impl.m_campaign.get_carryin_campaigns()));

		return result;
	}

	VA(0x00468f00, 0x29)
	void t_multi_scenario_body_impl::t_set_carryin_action::perform(t_multi_scenario_body_impl& impl) const
	{
		if (m_has_carryin)
			impl.m_campaign.set_carryin(m_campaigns);
		else
			impl.m_campaign.clear_carryin();
	}

	t_multi_scenario_body_impl::t_set_carryout_action::t_set_carryout_action(bool has_carryout)
		: m_has_carryout(has_carryout)
	{
	}

	VA(0x00468f30, 0x78)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_set_carryout_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_set_carryout_action(impl.m_campaign.has_carryout()));

		return result;
	}

	VA(0x00468fb0, 0x25)
	void t_multi_scenario_body_impl::t_set_carryout_action::perform(t_multi_scenario_body_impl& impl) const
	{
		if (m_has_carryout)
			impl.m_campaign.set_carryout();
		else
			impl.m_campaign.clear_carryout();
	}

	t_multi_scenario_body_impl::t_set_position_choice_action::t_set_position_choice_action(t_campaign_position_choice const& choice)
		: m_choice(choice)
	{
	}

	VA(0x00469100, 0xea)
	std::auto_ptr<t_multi_scenario_body_impl::t_action>
	t_multi_scenario_body_impl::t_set_position_choice_action::get_inverse(t_multi_scenario_body_impl& impl) const
	{
		std::auto_ptr<t_action> result(new t_set_position_choice_action(impl.m_campaign.get_choice()));

		return result;
	}

	VA(0x00469330, 0x13)
	void t_multi_scenario_body_impl::t_set_position_choice_action::perform(t_multi_scenario_body_impl& impl) const
	{
		impl.m_campaign.set_choice(m_choice);
	}

	VA(0x00469350, 0x56)
	t_multi_scenario_body_impl::t_multi_scenario_body_impl(t_multi_scenario_campaign_doc_body& body,
	                                                       t_editor_multi_scenario_campaign& campaign)
		: m_body(body), m_campaign(campaign), m_position(0), m_saved_position(k_no_saved_position)
	{
	}

	// Evidence: the actions that call insert_map, move_map and remove_map read their members from
	// the last to the first, as arguments are. The instances of notify stand in the order of
	// these three (0x0046f060 to 0x0046f350) and not in that of the actions. LINK dropped the
	// three. Their names are ours.
	void t_multi_scenario_body_impl::insert_map(t_editor_adventure_map const& map, int position, int map_id)
	{
		m_campaign.insert_map(map, position, map_id);
		notify(m_viewers, t_on_map_inserted(map_id));
	}

	void t_multi_scenario_body_impl::move_map(int map_id, int position)
	{
		int old_position = m_campaign.get_map_position(map_id);

		if (old_position != position)
		{
			notify(m_viewers, t_on_moving_map(map_id, old_position, position));
			m_campaign.move_map(map_id, position);
			notify(m_viewers, t_on_map_moved(map_id, old_position, position));
		}
	}

	void t_multi_scenario_body_impl::remove_map(int map_id)
	{
		notify(m_viewers, t_on_removing_map(map_id));
		m_campaign.remove_map(map_id);
		m_body.get_document().SetModifiedFlag();
	}

	VA(0x004693b0, 0x1d7)
	bool t_multi_scenario_body_impl::prompt_for_export(int map_id, std::string& path) const
	{
		std::string filter_name;
		std::string extension;

		get_file_filter(m_body.get_document(), filter_name, extension);
		std::string name;
		t_editor_adventure_map const& map = m_campaign.get_map(map_id);

		if (map.is_map_name_set())
		{
			name = map.get_map_name();
			name += extension;
		}
		return prompt_for_file_name(name, filter_name, extension, false, path);
	}

	VA(0x00469590, 0x3db)
	void t_multi_scenario_body_impl::add_undo_action(std::auto_ptr<t_action> action)
	{
		if (m_history.size() > m_position)
		{
			m_history.erase(m_history.begin() + m_position, m_history.end());
			if (m_saved_position >= m_position)
				m_saved_position = k_no_saved_position;
		}
		if (m_history.size() >= k_history_size)
		{
			m_history.pop_front();
			--m_position;
			if (m_saved_position == 0)
				m_saved_position = k_no_saved_position;
			else
				--m_saved_position;
		}
		m_history.push_back(action);
		m_position = m_history.size();
	}

	VA(0x00469970, 0x102)
	void t_multi_scenario_body_impl::redo()
	{
		t_campaign_doc& document = m_body.get_document();

		if (!document.IsModified())
		{
			m_saved_position = m_position;
			document.SetModifiedFlag();
		}
		t_shared_ptr<t_action>& action = m_history[m_position];
		std::auto_ptr<t_action> inverse(action->get_inverse(*this));

		action->perform(*this);
		action = inverse;
		++m_position;
		if (m_position == m_saved_position)
		{
			m_saved_position = k_no_saved_position;
			document.SetModifiedFlag(FALSE);
		}
	}

	VA(0x00469a80, 0x153)
	void t_multi_scenario_body_impl::save_undo_state()
	{
		std::auto_ptr<t_action> action(new t_multi_action);
		t_multi_action& group = dynamic_cast<t_multi_action&>(*action);
		int count = m_campaign.get_map_count();

		for (int i = 0; i < count; ++i)
		{
			int id = m_campaign.get_map_id(i);
			t_editor_adventure_map& map = m_campaign.get_map(id);

			std::auto_ptr<t_action> replacement(new t_replace_map_action(id, map));

			group.add(replacement);
		}
		add_undo_action(action);
	}

	VA(0x00469be0, 0x102)
	void t_multi_scenario_body_impl::undo()
	{
		t_campaign_doc& document = m_body.get_document();

		if (!document.IsModified())
		{
			m_saved_position = m_position;
			document.SetModifiedFlag();
		}
		t_shared_ptr<t_action>& action = m_history[--m_position];
		std::auto_ptr<t_action> inverse(action->get_inverse(*this));

		action->perform(*this);
		action = inverse;
		if (m_position == m_saved_position)
		{
			m_saved_position = k_no_saved_position;
			document.SetModifiedFlag(FALSE);
		}
	}
}

class t_multi_scenario_campaign_doc_body::t_impl : public t_multi_scenario_body_impl
{
public:
	t_impl(t_multi_scenario_campaign_doc_body& body, t_editor_multi_scenario_campaign& campaign)
		: t_multi_scenario_body_impl(body, campaign)
	{
	}
};

inline t_multi_scenario_campaign_doc_body::t_multi_scenario_campaign_doc_body(
	t_campaign_doc& document, t_editor_multi_scenario_campaign& campaign)
	: t_campaign_doc_body(document, campaign), m_impl(new t_impl(*this, campaign))
{
}

VA(0x00469d10, 0x1bd)
t_multi_scenario_campaign_doc_body::~t_multi_scenario_campaign_doc_body()
{
}

void t_multi_scenario_campaign_doc_body::accept(t_campaign_doc_body_visitor& visitor)
{
	visitor.visit(*this);
}

void t_multi_scenario_campaign_doc_body::accept(t_campaign_doc_body_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00469ed0, 0x68)
void t_multi_scenario_campaign_doc_body::add_viewer(t_multi_scenario_campaign_doc_body_viewer& viewer)
{
	t_impl& impl = *m_impl;

	impl.m_viewers.insert(&viewer);
}

// Evidence: the dialog is gone before the size is looked up, on both ways out of the test. A
// function that shows it and returns whether OK was pressed gives a value that is kept and tested
// again. The same in OnNewDocument.
VA(0x00469f40, 0x222)
int t_multi_scenario_campaign_doc_body::create_map()
{
	t_new_map_options options;

	options.m_size = k_map_size_medium;
	options.m_two_level = false;
	{
		t_new_map_dialog dialog(AfxGetMainWnd(), options);

		if (dialog.DoModal() != IDOK)
			return k_no_map;
	}
	int size = get_map_size(options.m_size);
	int levels = options.m_two_level ? 2 : 1;
	t_impl& impl = *m_impl;
	int id = impl.m_campaign.allocate_map_id();
	int position = impl.m_campaign.get_map_count();

	impl.execute(t_impl::t_insert_map_action(t_editor_adventure_map(size, levels), position, id));
	get_document().SetModifiedFlag();
	return id;
}

VA(0x0046a1d0, 0x644)
void t_multi_scenario_campaign_doc_body::edit_campaign_properties(CWnd* parent)
{
	t_impl& impl = *m_impl;
	std::string name(impl.m_campaign.get_name());
	std::string description(impl.m_campaign.get_description());
	bool has_carryout = impl.m_campaign.has_carryout();
	bool has_carryin = impl.m_campaign.has_carryin();
	t_string_vector campaigns = impl.m_campaign.get_carryin_campaigns();
	t_campaign_position_choice choice = impl.m_campaign.get_choice();

	if (::edit_campaign_properties(parent, name, description, has_carryin, campaigns, has_carryout, choice))
	{
		bool name_changed = name != impl.m_campaign.get_name();
		bool description_changed = description != impl.m_campaign.get_description();
		bool choice_changed = choice != impl.m_campaign.get_choice();
		bool carryout_changed = has_carryout != impl.m_campaign.has_carryout();
		bool carryin_changed = false;

		if (has_carryin != impl.m_campaign.has_carryin())
			carryin_changed = true;
		else if (has_carryin)
		{
			t_string_vector const& old = impl.m_campaign.get_carryin_campaigns();

			if (old.size() != campaigns.size())
				carryin_changed = true;
			else
			{
				t_string_vector::const_iterator it = old.begin();

				for (t_string_vector::const_iterator p = campaigns.begin();
				     !carryin_changed && p != campaigns.end(); ++p, ++it)
					if (*p != *it)
						carryin_changed = true;
			}
		}
		if (name_changed || description_changed || carryin_changed || carryout_changed || choice_changed)
		{
			t_impl::t_multi_action action;

			if (name_changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_name_action(name, true));

				action.add(change);
			}
			if (description_changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_description_action(description));

				action.add(change);
			}
			if (carryin_changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_carryin_action(has_carryin, campaigns));

				action.add(change);
			}
			if (carryout_changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_carryout_action(has_carryout));

				action.add(change);
			}
			if (choice_changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_position_choice_action(choice));

				action.add(change);
			}
			impl.execute(action);
			get_document().SetModifiedFlag();
		}
	}
}

namespace
{
	// A file obtained from the document must go back to it, even after an exception.
	class t_document_file
	{
	public:
		t_document_file(t_campaign_doc& document, char const* path, UINT flags, CFileException* error)
			: m_document(document)
		{
			CFile* file = document.GetFile(path, flags, error);

			m_file = file;
			m_abort = true;
		}
		~t_document_file();

		CFile* get() const
		{
			return m_file;
		}
		void done()
		{
			m_abort = false;
		}

	private:
		CDocument& m_document;
		CFile*     m_file;
		bool       m_abort;
	};
}

// Evidence: in the four import and export commands the place of the empty CWaitCursor in the
// exception cleanup counts one more local of four bytes than the file's guard has.
VA(0x0046aa50, 0x2e5)
void t_multi_scenario_campaign_doc_body::export_map(int map_id)
{
	t_impl& impl = *m_impl;
	std::string path;

	if (!impl.prompt_for_export(map_id, path))
		return;
	t_campaign_doc& document = get_document();
	CFileException error;
	t_document_file document_file(document, path.c_str(), CFile::modeCreate | CFile::modeReadWrite | CFile::shareExclusive, &error);

	CFile* file = document_file.get();

	if (!file)
	{
		document.ReportSaveLoadException(path.c_str(), &error, TRUE, AFX_IDP_INVALID_FILENAME);
		return;
	}
	t_editor_single_scenario_campaign campaign(impl.m_campaign.get_map(map_id));

	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer stream(*file);

		save_campaign(stream, campaign, get_file_name(path));
		if (stream.pubsync() == -1)
			throw new t_campaign_file_save_failure();
	}
	catch (CException* exception)
	{
		document.ReportSaveLoadException(path.c_str(), exception, TRUE, AFX_IDP_FAILED_TO_SAVE_DOC);
		exception->Delete();
		return;
	}
	document_file.done();
}

namespace
{
	VA(0x0046ada0, 0x1f)
	t_document_file::~t_document_file()
	{
		if (m_file != NULL)
			m_document.ReleaseFile(m_file, m_abort);
	}
}

VA(0x0046adc0, 0x2b3)
void t_multi_scenario_campaign_doc_body::export_text(std::ostream& stream) const
{
	t_impl const& impl = *m_impl;
	t_text_tag tag = make_text_tag(k_multi_tag);

	write_text_tag(stream, make_text_tag(k_begin_tag, tag));
	if (impl.m_campaign.is_name_set() && !impl.m_campaign.get_name().empty())
	{
		write_text_tag(stream, make_text_tag(k_campaign_name_tag, tag));
		::export_text(stream, impl.m_campaign.get_name());
	}
	if (!impl.m_campaign.get_description().empty())
	{
		write_text_tag(stream, make_text_tag(k_campaign_description_tag, tag));
		::export_text(stream, impl.m_campaign.get_description());
	}
	if (impl.m_campaign.has_carryin())
	{
		t_string_vector const& campaigns = impl.m_campaign.get_carryin_campaigns();
		int index = 0;

		for (t_string_vector::const_iterator it = campaigns.begin(); it != campaigns.end(); ++it, ++index)
		{
			t_text_tag name_tag = make_text_tag(format_string(k_campaign_carryin_name_tag, index), tag);

			write_text_tag(stream, name_tag);
			::export_text(stream, *it);
		}
	}
	t_campaign_position_choice const& choice = impl.m_campaign.get_choice();

	if (choice.is_enabled())
	{
		t_text_tag checkpoint = make_text_tag(k_campaign_position_choice_tag, tag);

		write_text_tag(stream, checkpoint);
		::export_text(stream, choice.get_text());
		for (t_player_color color = k_player_red; color < k_player_gray; enum_incr(color))
		{
			if (choice.has_custom_help(color))
			{
				write_text_tag(stream, checkpoint + color);
				::export_text(stream, choice.get_help_balloon_text(color));
				::export_text(stream, choice.get_right_click_text(color));
			}
		}
	}
	int count = impl.m_campaign.get_map_count();

	for (int i = 0; i < count; ++i)
	{
		t_text_tag map_tag = make_text_tag(format_string("%i", i), tag);
		int id = impl.m_campaign.get_map_id(i);

		impl.m_campaign.get_map(id).export_text(stream, map_tag);
	}
	write_text_tag(stream, make_text_tag(k_end_tag, tag));
}

VA(0x0046b080, 0x7)
t_editor_multi_scenario_campaign const& t_multi_scenario_campaign_doc_body::get_campaign() const
{
	return m_impl->m_campaign;
}

// Evidence: the file goes back to the document before the map is added to the campaign.
VA(0x0046b090, 0x3b5)
int t_multi_scenario_campaign_doc_body::import_map()
{
	t_impl& impl = *m_impl;
	std::string path;

	if (!impl.prompt_for_import(path))
		return k_no_map;
	t_owned_ptr<t_editor_single_scenario_campaign> campaign;
	t_campaign_doc& document = get_document();

	{
		CFileException error;
		t_document_file document_file(document, path.c_str(), CFile::modeRead | CFile::shareDenyWrite, &error);

		CFile* file = document_file.get();

		if (!file)
		{
			document.ReportSaveLoadException(path.c_str(), &error, FALSE, AFX_IDP_FAILED_TO_OPEN_DOC);
			return k_no_map;
		}
		try
		{
			CWaitCursor       wait_cursor;
			t_mfc_file_buffer stream(*file);

			campaign = load_single_scenario(stream, get_file_name(path));
		}
		catch (CException* exception)
		{
			document.ReportSaveLoadException(path.c_str(), exception, FALSE, AFX_IDP_FAILED_TO_OPEN_DOC);
			exception->Delete();
			return k_no_map;
		}
		document_file.done();
	}
	int id = impl.m_campaign.allocate_map_id();

	impl.execute(t_impl::t_insert_map_action(campaign->get_map(), impl.m_campaign.get_map_count(), id));
	document.SetModifiedFlag();
	return id;
}

VA(0x0046b450, 0x901)
void t_multi_scenario_campaign_doc_body::import_text(std::istream& stream)
{
	try
	{
		t_impl& impl = *m_impl;
		t_text_tag tag = make_text_tag(k_multi_tag);

		read_text_tag(stream, make_text_tag(k_begin_tag, tag));
		t_impl::t_multi_action action;

		if (impl.m_campaign.is_name_set() && !impl.m_campaign.get_name().empty())
		{
			read_text_tag(stream, make_text_tag(k_campaign_name_tag, tag));
			std::string name;

			::import_text(stream).swap(name);

			if (name != impl.m_campaign.get_name())
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_name_action(name, true));

				action.add(change);
			}
		}
		if (!impl.m_campaign.get_description().empty())
		{
			read_text_tag(stream, make_text_tag(k_campaign_description_tag, tag));
			std::string description;

			::import_text(stream).swap(description);

			if (description != impl.m_campaign.get_description())
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_description_action(description));

				action.add(change);
			}
		}
		if (impl.m_campaign.has_carryin())
		{
			t_string_vector names;
			t_string_vector const& campaigns = impl.m_campaign.get_carryin_campaigns();
			bool changed = false;

			names.reserve(campaigns.size());
			for (int index = 0; index < campaigns.size(); ++index)
			{
				t_text_tag name_tag = make_text_tag(format_string(k_campaign_carryin_name_tag, index), tag);

				read_text_tag(stream, name_tag);
				std::string name = ::import_text(stream);

				if (name != campaigns[index])
					changed = true;
				names.push_back(name);
			}
			if (changed)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_carryin_action(true, names));

				action.add(change);
			}
		}
		t_campaign_position_choice const& original = impl.m_campaign.get_choice();

		if (original.is_enabled())
		{
			t_campaign_position_choice choice = original;
			t_text_tag checkpoint = make_text_tag(k_campaign_position_choice_tag, tag);

			read_text_tag(stream, checkpoint);
			choice.set_text(::import_text(stream));
			for (t_player_color color = k_player_red; color < k_player_gray; enum_incr(color))
			{
				if (choice.has_custom_help(color))
				{
					read_text_tag(stream, checkpoint + color);
					std::string help_balloon_text = ::import_text(stream);
					std::string right_click_text = ::import_text(stream);

					choice.set_custom_help(color, help_balloon_text, right_click_text);
				}
			}
			if (choice != original)
			{
				std::auto_ptr<t_impl::t_action> change(new t_impl::t_set_position_choice_action(choice));

				action.add(change);
			}
		}
		int count = impl.m_campaign.get_map_count();
		int i;

		for (i = 0; i < count; ++i)
		{
			t_text_tag map_tag = make_text_tag(format_string("%i", i), tag);
			int id = impl.m_campaign.get_map_id(i);
			t_editor_adventure_map map = impl.m_campaign.get_map(id);

			map.import_text(stream, map_tag);
			std::auto_ptr<t_impl::t_action> change(new t_impl::t_replace_map_action(id, map));

			action.add(change);
		}
		read_text_tag(stream, make_text_tag(k_end_tag, tag));
		impl.execute(action);
		get_document().SetModifiedFlag();
		for (i = 0; i < count; ++i)
		{
			int id = impl.m_campaign.get_map_id(i);

			notify(impl.m_viewers, t_on_campaign_map_properties_changed(id));
		}
	}
	catch (t_import_text_error const&)
	{
		throw new t_text_file_import_failure();
	}
}

VA(0x0046bd60, 0xcd)
void t_multi_scenario_campaign_doc_body::move_map(int map_id, int new_position)
{
	m_impl->execute(t_impl::t_move_map_action(map_id, new_position));
	get_document().SetModifiedFlag();
}

VA(0x0046be30, 0x104)
t_editor_adventure_map t_multi_scenario_campaign_doc_body::remove_map(int map_id)
{
	t_impl& impl = *m_impl;
	t_editor_adventure_map map(impl.m_campaign.get_map(map_id));

	impl.execute(t_impl::t_remove_map_action(map_id));
	get_document().SetModifiedFlag();
	return map;
}

VA(0x0046bf40, 0xeb)
void t_multi_scenario_campaign_doc_body::remove_viewer(t_multi_scenario_campaign_doc_body_viewer& viewer)
{
	t_impl& impl = *m_impl;

	impl.m_viewers.erase(&viewer);
}

VA(0x0046c030, 0x3d)
void t_multi_scenario_campaign_doc_body::save(std::streambuf& stream, std::string const& name)
{
	t_impl& impl = *m_impl;

	if (!impl.m_campaign.is_name_set())
		set_name(name);
	t_campaign_doc_body::save(stream, name);
	impl.m_saved_position = k_no_saved_position;
}

VA(0x0046c070, 0x105)
void t_multi_scenario_campaign_doc_body::set_name(std::string const& name)
{
	m_impl->execute(t_impl::t_set_name_action(name, true));
	get_document().SetModifiedFlag();
}

bool t_multi_scenario_campaign_doc_body::can_redo() const
{
	return m_impl->m_position < m_impl->m_history.size();
}

bool t_multi_scenario_campaign_doc_body::can_undo() const
{
	return m_impl->m_position > 0;
}

VA(0x0046c180, 0x17)
bool t_multi_scenario_campaign_doc_body::edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
                                                             t_edit_script_context_info const& context)
{
	return edit_adventure_map(parent, adventure_map, context, true);
}

VA(0x0046c1a0, 0x8)
void t_multi_scenario_campaign_doc_body::redo()
{
	m_impl->redo();
}

VA(0x0046c1b0, 0x8)
void t_multi_scenario_campaign_doc_body::save_undo_state()
{
	m_impl->save_undo_state();
}

VA(0x0046c1c0, 0xae)
void t_multi_scenario_campaign_doc_body::save_undo_state(int map_id, t_editor_adventure_map const& adventure_map)
{
	std::auto_ptr<t_impl::t_action> replacement(new t_impl::t_replace_map_action(map_id, adventure_map));

	m_impl->add_undo_action(replacement);
}

VA(0x0046c270, 0x8)
void t_multi_scenario_campaign_doc_body::undo()
{
	m_impl->undo();
}

// Evidence: the runtime class at 0x722d60 has a NULL factory. The document template
// constructs the document in CreateNewDocument.
IMPLEMENT_DYNAMIC(t_campaign_doc, CDocument)

BEGIN_MESSAGE_MAP(t_campaign_doc, CDocument)
	ON_COMMAND(ID_FILE_EXPORT_TEXT, on_file_export_text)
	ON_COMMAND(ID_FILE_IMPORT_TEXT, on_file_import_text)
END_MESSAGE_MAP()

VA(0x0046c2a0, 0x1a)
t_campaign_doc::t_campaign_doc()
{
}

VA(0x0046c300, 0x6a)
t_campaign_doc::~t_campaign_doc()
{
}

VA(0x0046c370, 0x50)
BOOL t_campaign_doc::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	return (m_body.get() && m_body->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
	       || CDocument::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

VA(0x0046c3c0, 0x21e)
BOOL t_campaign_doc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;
	t_new_campaign_options options;

	options.m_size = k_map_size_medium;
	options.m_two_level = false;
	options.m_multi_scenario = false;
	{
		t_new_campaign_dialog dialog(AfxGetMainWnd(), options);

		if (dialog.DoModal() != IDOK)
			return FALSE;
	}
	int size = get_map_size(options.m_size);
	int levels = options.m_two_level ? 2 : 1;

	if (options.m_multi_scenario)
		m_campaign.reset(new t_editor_multi_scenario_campaign(size, levels));
	else
		m_campaign.reset(new t_editor_single_scenario_campaign(size, levels));
	m_body = t_campaign_doc_body_creater(*this).create(*m_campaign);
	return TRUE;
}

VA(0x0046c6b0, 0x22d)
void t_campaign_doc::Serialize(CArchive& ar)
{
	t_mfc_file_buffer stream(*ar.GetFile());
	std::string name = get_file_name(LPCTSTR(ar.GetFile()->GetFilePath()));

	if (ar.IsStoring())
		m_body->save(stream, name);
	else
	{
		try
		{
			m_campaign = load_campaign(stream, name);
		}
		catch (t_editor_adventure_map::t_unsupported_campaign_version const& failure)
		{
			throw new t_unsupported_campaign_file(failure.get_version());
		}
		m_body = t_campaign_doc_body_creater(*this).create(*m_campaign);
	}
	if (stream.pubsync() == -1)
		throw new t_campaign_file_save_failure();
}

VA(0x0046c900, 0x35)
void t_campaign_doc::DeleteContents()
{
	m_body.reset();
	m_campaign.reset();
	CDocument::DeleteContents();
}

VA(0x0046c940, 0x147)
void t_campaign_doc::ReportSaveLoadException(LPCTSTR lpszPathName, CException* e, BOOL bSaving, UINT nIDPDefault)
{
	t_file_io_failure* failure = dynamic_cast<t_file_io_failure*>(e);

	if (failure != NULL)
	{
		std::string message;

		failure->get_message(lpszPathName).swap(message);
		AfxMessageBox(message.c_str(), MB_ICONEXCLAMATION);
	}
	else
		CDocument::ReportSaveLoadException(lpszPathName, e, bSaving, nIDPDefault);
}

VA(0x0046ca90, 0x339)
void t_campaign_doc::on_file_export_text()
{
	if (m_campaign.get() == NULL)
		return;
	std::string path;

	if (!prompt_for_text_file_name(*this, false, path))
		return;
	CFileException error;
	t_document_file document_file(*this, path.c_str(), CFile::modeCreate | CFile::modeWrite | CFile::shareExclusive, &error);

	CFile* file = document_file.get();

	if (!file)
	{
		ReportSaveLoadException(path.c_str(), &error, TRUE, AFX_IDP_INVALID_FILENAME);
		return;
	}
	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer buffer(*file);
		std::ostream stream(&buffer);

		m_body->export_text(stream);
	}
	catch (CException* exception)
	{
		ReportSaveLoadException(path.c_str(), exception, TRUE, AFX_IDP_FAILED_TO_SAVE_DOC);
		exception->Delete();
		return;
	}
	document_file.done();
}

VA(0x0046cdf0, 0x34d)
void t_campaign_doc::on_file_import_text()
{
	if (m_campaign.get() == NULL)
		return;
	std::string path;

	if (!prompt_for_text_file_name(*this, true, path))
		return;
	CFileException error;
	t_document_file document_file(*this, path.c_str(), CFile::modeRead | CFile::shareDenyWrite, &error);

	CFile* file = document_file.get();

	if (!file)
	{
		ReportSaveLoadException(path.c_str(), &error, FALSE, AFX_IDP_FAILED_TO_OPEN_DOC);
		return;
	}
	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer buffer(*file);
		std::istream stream(&buffer);

		m_body->import_text(stream);
	}
	catch (CException* exception)
	{
		ReportSaveLoadException(path.c_str(), exception, FALSE, AFX_IDP_FAILED_TO_OPEN_DOC);
		exception->Delete();
		return;
	}
	document_file.done();
}
