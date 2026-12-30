// What the dialogs of objects, events and scripts know of the map around them.
#ifndef EDITOR_EDIT_CONTEXT_H
#define EDITOR_EDIT_CONTEXT_H

#include <optional>

#include "edit_adv_object_context.h"

class t_editor_adventure_map;
class t_editor_campaign;

namespace editor
{
	class t_document;

	// Variables that are named while a dialog is open belong to this edit. The map has their names when a script uses them.
	class t_edit_context final : public t_edit_adv_object_context
	{
	public:
		// Of the scenario that the document shows. The document stays as it is meanwhile.
		explicit t_edit_context(t_document const& document);

		void add_boolean_variable_name(std::string const& name) const override;
		void add_numeric_variable_name(std::string const& name) const override;
		t_editor_name_set const& get_boolean_variable_names() const override;
		t_editor_name_set const& get_campaign_hero_names() const override;
		t_editor_name_set const& get_deletion_marker_names() const override;
		t_editor_name_set const& get_hero_names() const override;
		t_editor_name_set const& get_numeric_variable_names() const override;
		t_editor_name_set const& get_placed_event_names() const override;
		t_editor_name_set const& get_town_names() const override;
		t_town_type get_town_type() const override;
		t_editor_name_set const& get_triggerable_event_names() const override;
		bool has_players() const override;

	private:
		t_editor_campaign const& m_campaign;
		i32 m_position;
		t_editor_adventure_map const& m_map;
		mutable std::optional<t_editor_name_set> m_boolean_variables;
		mutable std::optional<t_editor_name_set> m_numeric_variables;
		mutable std::optional<t_editor_name_set> m_campaign_heroes;
	};

	// The same for the scripts of a town, which can ask for its kind.
	class t_town_context final : public t_edit_script_context_info
	{
	public:
		t_town_context(t_edit_script_context_info const& context, t_town_type type);

		void add_boolean_variable_name(std::string const& name) const override;
		void add_numeric_variable_name(std::string const& name) const override;
		t_editor_name_set const& get_boolean_variable_names() const override;
		t_editor_name_set const& get_deletion_marker_names() const override;
		t_editor_name_set const& get_hero_names() const override;
		t_editor_name_set const& get_numeric_variable_names() const override;
		t_editor_name_set const& get_town_names() const override;
		t_town_type get_town_type() const override;
		t_editor_name_set const& get_triggerable_event_names() const override;

	private:
		t_edit_script_context_info const& m_context;
		t_town_type m_type;
	};
}

#endif
