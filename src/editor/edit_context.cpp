#include "precompiled.h"

#include "edit_context.h"

#include <utility>

#include "document.h"
#include "editor_adventure_map.h"
#include "editor_campaign.h"

namespace editor
{
	t_edit_context::t_edit_context(t_document const& document)
		: m_campaign(document.campaign()), m_position(document.position()), m_map(document.map())
	{
	}

	void t_edit_context::add_boolean_variable_name(std::string const& name) const
	{
		if (!m_boolean_variables)
			m_boolean_variables = m_map.get_boolean_variable_names();
		m_boolean_variables->insert(name);
	}

	void t_edit_context::add_numeric_variable_name(std::string const& name) const
	{
		if (!m_numeric_variables)
			m_numeric_variables = m_map.get_numeric_variable_names();
		m_numeric_variables->insert(name);
	}

	t_editor_name_set const& t_edit_context::get_boolean_variable_names() const
	{
		return m_boolean_variables ? *m_boolean_variables : m_map.get_boolean_variable_names();
	}

	t_editor_name_set const& t_edit_context::get_numeric_variable_names() const
	{
		return m_numeric_variables ? *m_numeric_variables : m_map.get_numeric_variable_names();
	}

	// Heroes come only from the scenarios before this one.
	t_editor_name_set const& t_edit_context::get_campaign_hero_names() const
	{
		if (!m_campaign_heroes)
		{
			m_campaign_heroes.emplace();
			for (i32 position = 0; position < m_position; ++position)
				for (auto const& name : m_campaign.get_map(m_campaign.get_map_id(position)).get_hero_names())
					m_campaign_heroes->insert(name);
		}
		return *m_campaign_heroes;
	}

	t_editor_name_set const& t_edit_context::get_deletion_marker_names() const
	{
		return m_map.get_deletion_marker_names();
	}

	t_editor_name_set const& t_edit_context::get_hero_names() const
	{
		return m_map.get_hero_names();
	}

	t_editor_name_set const& t_edit_context::get_placed_event_names() const
	{
		return m_map.get_placed_event_names();
	}

	t_editor_name_set const& t_edit_context::get_town_names() const
	{
		return m_map.get_town_names();
	}

	t_town_type t_edit_context::get_town_type() const
	{
		return k_town_none;
	}

	t_editor_name_set const& t_edit_context::get_triggerable_event_names() const
	{
		return m_map.get_triggerable_event_names();
	}

	bool t_edit_context::has_players() const
	{
		return true;
	}

	t_town_context::t_town_context(t_edit_script_context_info const& context, t_town_type type)
		: m_context(context), m_type(type)
	{
	}

	void t_town_context::add_boolean_variable_name(std::string const& name) const
	{
		m_context.add_boolean_variable_name(name);
	}

	void t_town_context::add_numeric_variable_name(std::string const& name) const
	{
		m_context.add_numeric_variable_name(name);
	}

	t_editor_name_set const& t_town_context::get_boolean_variable_names() const
	{
		return m_context.get_boolean_variable_names();
	}

	t_editor_name_set const& t_town_context::get_deletion_marker_names() const
	{
		return m_context.get_deletion_marker_names();
	}

	t_editor_name_set const& t_town_context::get_hero_names() const
	{
		return m_context.get_hero_names();
	}

	t_editor_name_set const& t_town_context::get_numeric_variable_names() const
	{
		return m_context.get_numeric_variable_names();
	}

	t_editor_name_set const& t_town_context::get_town_names() const
	{
		return m_context.get_town_names();
	}

	t_town_type t_town_context::get_town_type() const
	{
		return m_type;
	}

	t_editor_name_set const& t_town_context::get_triggerable_event_names() const
	{
		return m_context.get_triggerable_event_names();
	}
}
