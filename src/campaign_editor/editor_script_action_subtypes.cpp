#include "editor_script_action_subtypes.h"

#include <map>

#include "campaign_editor_strings.h"
#include "creature_traits.h"
#include "edit_script_context_info.h"
#include "editor_player_name.h"
#include "editor_script_action_factory.h"
#include "editor_script_target_names.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "get_editor_army_stack_description.h"
#include "keyword_replacer.h"
#include "replace_keywords.h"
#include "skill_properties.h"
#include "spell_properties.h"

char const* t_failed_to_read_script_action::what() const
{
	return "";
}

namespace
{
	std::string quote(std::string const& text)
	{
		std::string result;

		result.reserve(text.size() + 2);
		result += '\'';
		result += text;
		result += '\'';
		return result;
	}

	// Each action registers a factory that has the next one as its only member.
	template <t_script_action_type t_type>
	class t_action_subtype_factory : private t_editor_script_action_factory
	{
	public:
		t_action_subtype_factory();

		virtual std::auto_ptr<t_editor_script_action> read(std::streambuf& stream, int version) const;

	private:
		t_action_subtype_factory<static_cast<t_script_action_type>(t_type + 1)> m_next;
	};

	template <t_script_action_type t_type>
	t_action_subtype_factory<t_type>::t_action_subtype_factory()
		: t_editor_script_action_factory(t_type)
	{
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_action_subtype_factory<t_type>::read(std::streambuf& stream, int version) const
	{
		typedef typename t_editor_script_action_class<t_type>::t_class t_class;

		try
		{
			return std::auto_ptr<t_editor_script_action>(new t_class(stream, version));
		}
		catch (t_failed_to_read_script_action const&)
		{
		}

		return std::auto_ptr<t_editor_script_action>(NULL);
	}

	template <>
	class t_action_subtype_factory<k_script_action_type_count>
	{
	};

	t_action_subtype_factory<k_script_build_building> g_factories;

	int const  k_indent_width = 4;
	char const k_ellipsis[] = "...";
	int const  k_ellipsis_size = sizeof(k_ellipsis) - 1;
}

std::string indent_text(std::string const& text, int indent)
{
	std::string result;

	result.reserve(indent * k_indent_width + text.size());
	result.append(indent * k_indent_width, ' ');
	result += text;
	return result;
}

std::string first_line(std::string const& text)
{
	std::string::size_type end = text.find('\n');
	if (end == std::string::npos)
		return text;

	std::string result;

	result.reserve(end + k_ellipsis_size);
	result.append(text, 0, end);
	result += k_ellipsis;
	return result;
}

std::string describe_player_message(std::string const& format, t_script_player_target target,
                                    std::string const& text, int indent)
{
	return indent_text(replace_keywords(format,
	                                    "%text", first_line(text),
	                                    "%player", get_target_name(target)), indent);
}

std::string describe_artifacts(std::string const& format,
                               t_editor_script_artifact_action_base const& action, int indent)
{
	t_keyword_replacer replace;
	std::string const  keyword = "%artifact_list";
	int const          count = action.get_artifact_count();

	for (int i = 0; i < count; ++i)
		replace.add_to_list(keyword, i + 1, action.get_artifact(i).get_name());
	replace.add_keyword("%target", get_target_name(action.get_target()));
	return indent_text(replace(format), indent);
}

std::string describe_hero_attribute(t_editor_script_adjust_hero_attribute_base const& action, int indent,
                                    bool increase, t_editor_hero_attribute attribute)
{
	t_external_string const& duration = action.is_permanent()
		? k_script_adjust_attribute_permanently_str : k_script_adjust_attribute_temporarily_str;
	t_keyword_replacer replace;

	replace.add_keyword("%adjustment_type", increase ? k_increase_str : k_decrease_str);
	replace.add_keyword("%attribute", get_hero_attribute_name(attribute));
	replace.add_keyword("%target", get_target_name(action.get_target()));
	replace.add_keyword("%adjustment_amount", format_string("%i", action.get_adjustment()));
	replace.add_keyword("%duration", duration);
	return indent_text(replace(k_script_adjust_hero_attribute_description_fmt_str), indent);
}

std::string describe_cur_spell_points(t_editor_script_adjust_cur_spell_points_base const& action,
                                      int indent, bool increase)
{
	return indent_text(replace_keywords(k_script_adjust_cur_spell_points_description_fmt_str,
	                                    "%adjustment_type", increase ? k_increase_str : k_decrease_str,
	                                    "%target", get_target_name(action.get_target()),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string describe_luck_or_morale(t_editor_script_adjust_luck_or_morale_base const& action, int indent,
                                    bool increase, bool luck)
{
	t_keyword_replacer replace;

	replace.add_keyword("%adjustment_type", increase ? k_increase_str : k_decrease_str);
	replace.add_keyword("%attribute", luck ? k_luck_str : k_morale_str);
	replace.add_keyword("%target", get_target_name(action.get_target()));
	replace.add_keyword("%adjustment_amount", format_string("%i", action.get_adjustment()));
	return indent_text(replace(k_script_adjust_luck_or_morale_description_fmt_str), indent);
}

std::string describe_materials(std::string const& format,
                               t_editor_script_material_action_base const& action, int indent)
{
	t_keyword_replacer replace;

	for (t_material material = k_gold; material < k_material_count; enum_incr(material))
	{
		int amount = action.get_materials()[material];

		if (amount > 0)
			replace.add_material(amount, material);
	}
	replace.add_keyword("%target", get_target_name(action.get_target()));
	return indent_text(replace(format), indent);
}

std::string describe_creatures(std::string const& format,
                               t_editor_script_creature_action_base const& action, int indent)
{
	return indent_text(replace_keywords(format,
	                                    "%quantity", format_string("%i", action.get_quantity()),
	                                    "%creatures", get_creature_name(action.get_creature_type(),
	                                                                    action.get_quantity(), false, false),
	                                    "%target", get_target_name(action.get_target())), indent);
}

std::string describe_population(std::string const& format, t_editor_script_adjust_population_base const& action,
                                t_town_type town, int indent)
{
	return indent_text(replace_keywords(format,
	                                    "%dwelling", get_building_name(town, enum_add(
	                                        k_building_dwelling_1, action.get_dwelling_number())),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_clear_loss_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_clear_loss_condition_text_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_clear_victory_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_clear_victory_condition_text_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_disable_std_victory_condition> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_disable_std_victory_condition_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_enable_std_victory_condition> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_enable_std_victory_condition_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_lose> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_lose_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_win> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_win_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_action const& action,
                            t_edit_script_context_info const& context, int indent)
{
	typedef std::map<t_script_action_type, t_external_string const*> t_table;

	static t_table names;
	static bool    initialized = false;

	if (!initialized)
	{
		static t_table::value_type const k_names[] = {
			t_table::value_type(k_script_no_op, &k_script_no_op_description_str),
			t_table::value_type(k_script_remove_script, &k_script_remove_script_description_str),
			t_table::value_type(k_script_remove_this_adv_object, &k_script_remove_this_adv_object_description_str),
		};

		names.insert(k_names, k_names + sizeof(k_names) / sizeof(k_names[0]));
		initialized = true;
	}

	t_table::const_iterator entry = names.find(action.get_type());

	return indent_text(*entry->second, indent);
}

// An empty sequence has the same effect as the explicit no-op.
inline bool is_empty(t_editor_script_action const& action)
{
	if (action.get_type() == k_script_no_op)
		return true;

	t_editor_script_sequence const* sequence = dynamic_cast<t_editor_script_sequence const*>(&action);
	return sequence && sequence->get_subaction_count() == 0;
}

std::string get_description(t_editor_script_conditional const& action,
                            t_edit_script_context_info const& context, int indent)
{
	std::string result;

	{
		std::string condition;

		action.get_condition().get_description().swap(condition);
		indent_text(replace_keywords(k_script_if_then_fmt_str, "%condition", condition), indent).swap(result);
	}
	result += '\n';
	result += action.get_true_subaction().get_description(context, indent + 1);
	if (!is_empty(action.get_false_subaction()))
	{
		result += '\n';
		result += indent_text(k_script_else_str, indent);
		result += '\n';
		result += action.get_false_subaction().get_description(context, indent + 1);
	}
	return result;
}

std::string get_description(t_editor_script_question const& action,
                            t_edit_script_context_info const& context, int indent)
{
	std::string result;

	indent_text(replace_keywords(k_script_question_description_fmt_str,
	                             "%question", first_line(action.get_text())), indent).swap(result);
	result += '\n';
	result += action.get_true_subaction().get_description(context, indent + 1);
	if (!is_empty(action.get_false_subaction()))
	{
		result += '\n';
		result += indent_text(k_script_else_str, indent);
		result += '\n';
		result += action.get_false_subaction().get_description(context, indent + 1);
	}
	return result;
}

std::string get_description(t_editor_script_sequence const& action,
                            t_edit_script_context_info const& context, int indent)
{
	std::string result;
	int const   count = action.get_subaction_count();

	if (count == 0)
		return indent_text(k_script_no_op_description_str, indent);

	int i = 0;

	for (;;)
	{
		result += action.get_subaction(i).get_description(context, indent);
		if (++i >= count)
			break;
		result += '\n';
	}
	return result;
}

template <t_script_action_type t_type, class t_expression>
std::string describe_set_variable(t_editor_script_set_variable<t_type, t_expression> const& action, int indent)
{
	return indent_text(replace_keywords(k_script_set_variable_description_fmt_str,
	                                    "%variable", quote(action.get_variable_name()),
	                                    "%expression", quote(action.get_expression().get_description())), indent);
}

std::string get_description(t_editor_script_set_boolean_variable const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_set_variable(action, indent);
}

std::string get_description(t_editor_script_set_numeric_variable const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_set_variable(action, indent);
}

std::string get_description(t_editor_script_set_player_message<k_script_set_loss_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_player_message(k_script_set_loss_condition_text_description_fmt_str,
	                               action.get_target(), action.get_text(), indent);
}

std::string get_description(t_editor_script_set_player_message<k_script_set_victory_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_player_message(k_script_set_victory_condition_text_description_fmt_str,
	                               action.get_target(), action.get_text(), indent);
}

std::string get_description(t_editor_script_display_text const& action,
                            t_edit_script_context_info const& context, int indent)
{
	std::string result;

	indent_text(replace_keywords(k_script_display_text_description_fmt_str,
	                             "%text", first_line(action.get_text())), indent).swap(result);

	int const count = action.get_subaction_count();

	for (int i = 0; i < count; ++i)
	{
		result += '\n';
		result += action.get_subaction(i).get_description(context, indent + 1);
	}
	return result;
}

std::string get_description(t_editor_script_artifact_action<k_script_give_artifacts> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_artifacts(k_script_give_artifacts_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_artifact_action<k_script_take_artifacts> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_artifacts(k_script_take_artifacts_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_decrease_damage const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, false, action.get_attribute());
}

std::string get_description(t_editor_script_decrease_max_hit_points const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, false, action.get_attribute());
}

std::string get_description(t_editor_script_decrease_max_spell_points const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, false, action.get_attribute());
}

std::string get_description(t_editor_script_decrease_speed const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, false, action.get_attribute());
}

std::string get_description(t_editor_script_increase_damage const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, true, action.get_attribute());
}

std::string get_description(t_editor_script_increase_max_hit_points const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, true, action.get_attribute());
}

std::string get_description(t_editor_script_increase_max_spell_points const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, true, action.get_attribute());
}

std::string get_description(t_editor_script_increase_speed const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_hero_attribute(action, indent, true, action.get_attribute());
}

std::string get_description(t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_cur_spell_points(action, indent, false);
}

std::string get_description(t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_cur_spell_points(action, indent, true);
}

std::string get_description(t_editor_script_increase_experience const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_increase_experience_description_fmt_str,
	                                    "%target", get_target_name(action.get_target()),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string get_description(t_editor_script_increase_experience_level const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_increase_experience_level_description_fmt_str,
	                                    "%target", get_target_name(action.get_target()),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_decrease_luck> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_luck_or_morale(action, indent, false, true);
}

std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_decrease_morale> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_luck_or_morale(action, indent, false, false);
}

std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_increase_luck> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_luck_or_morale(action, indent, true, true);
}

std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_increase_morale> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_luck_or_morale(action, indent, true, false);
}

std::string get_description(t_editor_script_material_action<k_script_give_materials> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_materials(k_script_give_materials_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_material_action<k_script_take_materials> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_materials(k_script_take_materials_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_give_spell const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_give_spell_description_fmt_str,
	                                    "%target", get_target_name(action.get_target()),
	                                    "%spell", get_spell_name(action.get_spell())), indent);
}

std::string get_description(t_editor_script_increase_cur_movement const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_increase_cur_movement_description_fmt_str,
	                                    "%target", get_target_name(action.get_target()),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string get_description(t_editor_script_change_owner const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_change_owner_description_fmt_str,
	                                    "%player", get_editor_player_name(action.get_owner_color())), indent);
}

std::string get_description(t_editor_script_increase_skill const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_increase_skill_description_fmt_str,
	                                    "%skill_type", get_name(action.get_skill_type()),
	                                    "%target", get_target_name(action.get_target()),
	                                    "%adjustment_amount", format_string("%i", action.get_adjustment())), indent);
}

std::string get_description(t_editor_script_give_skill const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_give_skill_description_fmt_str,
	                                    "%skill", get_name(t_skill(action.get_skill_type(), action.get_mastery())),
	                                    "%target", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_creature_action<k_script_give_creatures> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_creatures(k_script_give_creatures_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_creature_action<k_script_take_creatures> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_creatures(k_script_take_creatures_description_fmt_str, action, indent);
}

std::string get_description(t_editor_script_delete_adv_objects const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_delete_adv_objects_description_fmt_str,
	                                    "%marker_name", action.get_marker_name()), indent);
}

std::string get_description(t_editor_script_trigger_event const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_trigger_event_description_fmt_str,
	                                    "%event_name", action.get_event_name()), indent);
}

std::string get_description(t_editor_script_adjust_population<k_script_decrease_population> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_population(k_script_decrease_population_description_fmt_str, action, context.get_town_type(), indent);
}

std::string get_description(t_editor_script_adjust_population<k_script_increase_population> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_population(k_script_increase_population_description_fmt_str, action, context.get_town_type(), indent);
}

std::string get_description(t_editor_script_build_building const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_build_building_description_fmt_str,
	                                    "%building", get_building_name(context.get_town_type(),
	                                                                    action.get_building())), indent);
}

std::string get_description(t_editor_script_combat const& action,
                            t_edit_script_context_info const& context, int indent)
{
	t_keyword_replacer replace;

	replace.add_keyword("%target", get_target_name(action.get_target()));

	t_editor_army_troops const& troops = action.get_opponents();
	int count = 0;

	for (int i = 0; i < t_editor_army_troops::k_stack_count; ++i)
	{
		t_editor_army_stack const* stack = troops.get_stack(i);

		if (stack)
			replace.add_to_list("%troops", ++count, get_editor_army_stack_description(*stack));
	}

	std::string result;

	indent_text(replace(k_script_combat_description_fmt_str), indent).swap(result);
	result += '\n';
	result += action.get_true_subaction().get_description(context, indent + 1);
	if (!is_empty(action.get_false_subaction()))
	{
		result += '\n';
		result += indent_text(k_script_else_str, indent);
		result += '\n';
		result += action.get_false_subaction().get_description(context, indent + 1);
	}
	return result;
}

std::string get_description(t_editor_script_simple_player_action<k_script_clear_loss_message> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_clear_loss_message_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_simple_player_action<k_script_clear_victory_message> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return indent_text(replace_keywords(k_script_clear_victory_message_description_fmt_str,
	                                    "%player", get_target_name(action.get_target())), indent);
}

std::string get_description(t_editor_script_set_player_message<k_script_set_loss_message> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_player_message(k_script_set_loss_message_description_fmt_str,
	                               action.get_target(), action.get_text(), indent);
}

std::string get_description(t_editor_script_set_player_message<k_script_set_victory_message> const& action,
                            t_edit_script_context_info const& context, int indent)
{
	return describe_player_message(k_script_set_victory_message_description_fmt_str,
	                               action.get_target(), action.get_text(), indent);
}

t_editor_script_player_action_base::t_editor_script_player_action_base(std::streambuf& stream, int version)
{
	if (!read(stream, version))
		throw t_failed_to_read_script_action();
}

bool t_editor_script_player_action_base::read(std::streambuf& stream, int version)
{
	try
	{
		return read_script_target_from_map(stream, version, m_target);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
}

bool t_editor_script_player_action_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_script_branch_action_base::read(std::streambuf& stream, int version)
{
	t_owned_ptr<t_editor_script_action> true_subaction(t_editor_script_action::read(stream, version));

	if (true_subaction.get() == NULL)
		return false;

	t_owned_ptr<t_editor_script_action> false_subaction(t_editor_script_action::read(stream, version));

	if (false_subaction.get() == NULL)
		return false;
	m_true_subaction_ptr.swap(true_subaction);
	m_false_subaction_ptr.swap(false_subaction);
	return true;
}

t_editor_script_conditional::t_editor_script_conditional(t_editor_script_conditional const& other)
	: t_editor_script_action_subtype_base<k_script_conditional>(other), t_editor_script_branch_action_base(other),
	  m_condition_ptr(other.m_condition_ptr->clone())
{
}

t_editor_script_conditional::t_editor_script_conditional(
	std::auto_ptr<t_editor_script_boolean_expression> condition, std::auto_ptr<t_editor_script_action> true_subaction,
	std::auto_ptr<t_editor_script_action> false_subaction)
	: t_editor_script_branch_action_base(true_subaction, false_subaction), m_condition_ptr(condition)
{
}

t_editor_script_conditional::t_editor_script_conditional(std::streambuf& stream, int version)
	: m_condition_ptr(t_editor_script_boolean_expression::read(stream, version))
{
	if (m_condition_ptr.get() == NULL || !t_editor_script_branch_action_base::read(stream, version))
		throw t_failed_to_read_script_action();
}

void t_editor_script_conditional::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_branch_action_base::export_text(stream);
	m_condition_ptr->export_text(stream);
}

bool t_editor_script_conditional::has_text() const
{
	return t_editor_script_action::has_text()
	    || t_editor_script_branch_action_base::has_text()
	    || m_condition_ptr->has_text();
}

void t_editor_script_conditional::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_branch_action_base::import_text(stream);
		m_condition_ptr->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_conditional, t_base_error>();
	}
}

bool t_editor_script_conditional::write_data(std::streambuf& stream) const
{
	return m_condition_ptr->write(stream) && t_editor_script_branch_action_base::write(stream);
}

t_editor_script_question::t_editor_script_question(
	std::string const& text, std::auto_ptr<t_editor_script_action> true_subaction,
	std::auto_ptr<t_editor_script_action> false_subaction)
	: t_editor_script_branch_action_base(true_subaction, false_subaction), m_text(text)
{
}

void t_editor_script_question::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_branch_action_base::export_text(stream);
	if (!m_text.empty())
		::export_text(stream, m_text);
}

bool t_editor_script_question::has_text() const
{
	return t_editor_script_action::has_text()
	    || t_editor_script_branch_action_base::has_text()
	    || !m_text.empty();
}

void t_editor_script_question::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_branch_action_base::import_text(stream);
		if (!m_text.empty())
			::import_text(stream).swap(m_text);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_question, t_base_error>();
	}
}

bool t_editor_script_question::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_text) && t_editor_script_branch_action_base::write(stream);
}

bool operator==(t_editor_script_sequence_base const& left, t_editor_script_sequence_base const& right)
{
	int count = left.get_subaction_count();

	if (right.get_subaction_count() != count)
		return false;
	for (int i = 0; i < count; ++i)
		if (!left.get_subaction(i).equals(right.get_subaction(i)))
			return false;
	return true;
}

t_editor_script_sequence_base::t_editor_script_sequence_base(t_action_vector const& actions)
{
	m_subactions.reserve(actions.size());

	t_action_vector::const_iterator end = actions.end();

	for (t_action_vector::const_iterator i = actions.begin(); i != end; ++i)
		m_subactions.push_back((*i)->clone());
}

t_editor_script_sequence_base::t_editor_script_sequence_base(t_editor_script_sequence_base const& other)
{
	m_subactions.reserve(other.m_subactions.size());

	t_action_vector::const_iterator end = other.m_subactions.end();

	for (t_action_vector::const_iterator i = other.m_subactions.begin(); i != end; ++i)
		m_subactions.push_back((*i)->clone());
}

t_editor_script_sequence_base::t_editor_script_sequence_base(std::streambuf& stream, int version)
{
	if (!read(stream, version))
		throw t_failed_to_read_script_action();
}

bool t_editor_script_sequence_base::read(std::streambuf& stream, int version)
{
	try
	{
		int count = get<unsigned short>(stream);

		m_subactions.reserve(count);
		while (count > 0)
		{
			std::auto_ptr<t_editor_script_action> action = t_editor_script_action::read(stream, version);

			if (action.get() == NULL)
				return false;
			m_subactions.push_back(action);
			--count;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_script_sequence_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, m_subactions.size());

		t_action_vector::const_iterator end = m_subactions.end();

		for (t_action_vector::const_iterator i = m_subactions.begin(); i != end; ++i)
			if (!(*i)->write(stream))
				return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

inline void t_editor_script_sequence_base::export_text(std::ostream& stream) const
{
	t_action_vector::const_iterator end = m_subactions.end();

	for (t_action_vector::const_iterator i = m_subactions.begin(); i != end; ++i)
		(*i)->export_text(stream);
}

inline bool t_editor_script_sequence_base::has_text() const
{
	t_action_vector::const_iterator end = m_subactions.end();

	for (t_action_vector::const_iterator i = m_subactions.begin(); i != end; ++i)
		if ((*i)->has_text())
			return true;
	return false;
}

inline void t_editor_script_sequence_base::import_text(std::istream& stream)
{
	t_action_vector::const_iterator end = m_subactions.end();

	for (t_action_vector::const_iterator i = m_subactions.begin(); i != end; ++i)
		(*i)->import_text(stream);
}

t_editor_script_sequence::t_editor_script_sequence(std::streambuf& stream, int version)
	: t_editor_script_sequence_base(stream, version)
{
}

void t_editor_script_sequence::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_sequence_base::export_text(stream);
}

bool t_editor_script_sequence::has_text() const
{
	return t_editor_script_action::has_text()
	    || t_editor_script_sequence_base::has_text();
}

void t_editor_script_sequence::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_sequence_base::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_sequence, t_base_error>();
	}
}

bool t_editor_script_sequence::write_data(std::streambuf& stream) const
{
	return t_editor_script_sequence_base::write(stream);
}

void t_editor_script_set_player_message_base::export_text(std::ostream& stream) const
{
	if (!m_text.empty())
		::export_text(stream, m_text);
}

bool t_editor_script_set_player_message_base::has_text() const
{
	return !m_text.empty();
}

void t_editor_script_set_player_message_base::import_text(std::istream& stream)
{
	if (!m_text.empty())
		::import_text(stream).swap(m_text);
}

bool t_editor_script_set_player_message_base::write(std::streambuf& stream) const
{
	return t_editor_script_player_action_base::write(stream) && write_string16(stream, m_text);
}

t_editor_script_display_text::t_editor_script_display_text(std::string const& text, t_action_vector const& actions)
	: t_editor_script_sequence_base(actions), m_text(text)
{
}

void t_editor_script_display_text::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_sequence_base::export_text(stream);
	if (!m_text.empty())
		::export_text(stream, m_text);
}

bool t_editor_script_display_text::has_text() const
{
	return t_editor_script_action::has_text()
	    || t_editor_script_sequence_base::has_text()
	    || !m_text.empty();
}

void t_editor_script_display_text::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_sequence_base::import_text(stream);
		if (!m_text.empty())
			::import_text(stream).swap(m_text);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_display_text, t_base_error>();
	}
}

bool t_editor_script_display_text::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_text) && t_editor_script_sequence_base::write(stream);
}

bool operator==(t_editor_script_artifact_action_base const& left, t_editor_script_artifact_action_base const& right)
{
	if (left.get_target() != right.get_target() || left.get_artifact_count() != right.get_artifact_count())
		return false;

	int count = left.get_artifact_count();

	for (int i = 0; i < count; ++i)
		if (!(left.get_artifact(i) == right.get_artifact(i)))
			return false;
	return true;
}

t_editor_script_artifact_action_base::t_editor_script_artifact_action_base(
	t_script_stack_target target, t_artifact_vector const& artifacts)
	: m_target(target)
{
	m_artifacts.reserve(artifacts.size());

	t_artifact_vector::const_iterator end = artifacts.end();

	for (t_artifact_vector::const_iterator i = artifacts.begin(); i != end; ++i)
		m_artifacts.push_back((*i)->clone());
}

t_editor_script_artifact_action_base::t_editor_script_artifact_action_base(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();

		int count = get<unsigned short>(stream);

		m_artifacts.reserve(count);
		while (count > 0)
		{
			m_artifacts.push_back(read_artifact(stream));
			if (m_artifacts.back().get() == NULL)
				throw t_failed_to_read_script_action();
			--count;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

t_editor_script_artifact_action_base::t_editor_script_artifact_action_base(
	t_editor_script_artifact_action_base const& other)
	: m_target(other.m_target)
{
	m_artifacts.reserve(other.m_artifacts.size());

	t_artifact_vector::const_iterator end = other.m_artifacts.end();

	for (t_artifact_vector::const_iterator i = other.m_artifacts.begin(); i != end; ++i)
		m_artifacts.push_back((*i)->clone());
}

t_editor_script_artifact_action_base::~t_editor_script_artifact_action_base()
{
}

// Retail bug: A failed write of an individual artifact does not stop the list or
// report a failure to the caller.
bool t_editor_script_artifact_action_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned short>(stream, m_artifacts.size());

		t_artifact_vector::const_iterator end = m_artifacts.end();

		for (t_artifact_vector::const_iterator i = m_artifacts.begin(); i != end; ++i)
			write_artifact(stream, **i);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_adjust_hero_attribute_base::t_editor_script_adjust_hero_attribute_base(
	std::streambuf& stream, int version, int maximum)
	: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>(stream, version, 1, maximum)
{
	try
	{
		m_is_permanent = get<unsigned char>(stream) != 0;
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_adjust_hero_attribute_base::write(std::streambuf& stream) const
{
	if (!t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>::write(stream))
		return false;
	try
	{
		put<unsigned char>(stream, m_is_permanent);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_material_range get_script_material_range(t_material material)
{
	static t_material_ranges<0, false> const k_ranges;

	return k_ranges[material];
}

t_editor_script_material_action_base::t_editor_script_material_action_base(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();

		bool has_materials = false;

		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			int              amount = get<int>(stream);
			t_material_range range = get_script_material_range(material);

			if (amount < range.minimum || amount > range.maximum)
				throw t_failed_to_read_script_action();
			if (amount > 0)
				has_materials = true;
			m_materials[material] = amount;
		}
		if (!has_materials)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

// Retail bug: The material writer catches a read failure. A write failure escapes.
bool t_editor_script_material_action_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
			put<long>(stream, m_materials[material]);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_give_spell::t_editor_script_give_spell(std::streambuf& stream, int version)
{
	try
	{
		m_target = static_cast<t_script_hero_target>(get<unsigned char>(stream));
		if (m_target < k_script_hero_target_this || m_target >= k_script_hero_target_count)
			throw t_failed_to_read_script_action();
		m_spell = static_cast<t_spell>(get<unsigned short>(stream));
		if (m_spell < k_spell_acid || m_spell >= k_spell_count || !is_teachable(m_spell))
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_give_spell::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_target);
		put<unsigned short>(stream, m_spell);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_change_owner::t_editor_script_change_owner(std::streambuf& stream, int version)
{
	try
	{
		m_owner_color = static_cast<t_player_color>(get<unsigned char>(stream));
		if (m_owner_color < k_player_red || m_owner_color >= k_player_color_count)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_change_owner::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_owner_color);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_increase_skill::t_editor_script_increase_skill(std::streambuf& stream, int version)
	: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>(
	      stream, version, 1, k_skill_mastery_count)
{
	try
	{
		m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
		if (m_skill_type < k_skill_tactics || m_skill_type >= k_skill_type_count)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_increase_skill::write_data(std::streambuf& stream) const
{
	if (!t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>::write(stream))
		return false;
	try
	{
		put<unsigned char>(stream, m_skill_type);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_give_skill::t_editor_script_give_skill(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();
		m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
		if (m_skill_type < k_skill_tactics || m_skill_type >= k_skill_type_count)
			throw t_failed_to_read_script_action();
		m_mastery = static_cast<t_skill_mastery>(get<unsigned char>(stream));
		if (m_mastery < k_mastery_basic || m_mastery >= k_skill_mastery_count)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_give_skill::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_skill_type);
		put<unsigned char>(stream, m_mastery);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_creature_action_base::t_editor_script_creature_action_base(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();
		m_creature_type = static_cast<t_creature_type>(get<unsigned short>(stream));
		if (m_creature_type < k_creature_air_elemental || m_creature_type >= k_creature_count)
			throw t_failed_to_read_script_action();
		m_quantity = get<unsigned short>(stream);
		if (m_quantity < 1 || m_quantity > k_maximum_quantity)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_creature_action_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned short>(stream, m_creature_type);
		put<unsigned short>(stream, m_quantity);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_script_delete_adv_objects::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_marker_name);
}

bool t_editor_script_trigger_event::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_event_name);
}

t_editor_script_adjust_population_base::t_editor_script_adjust_population_base(std::streambuf& stream, int version)
{
	try
	{
		m_dwelling_number = get<unsigned char>(stream);
		if (m_dwelling_number < 0 || m_dwelling_number >= k_dwelling_count)
			throw t_failed_to_read_script_action();
		m_adjustment = get<unsigned short>(stream);
		if (m_adjustment < 1 || m_adjustment > k_maximum_adjustment)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_adjust_population_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_dwelling_number);
		put<unsigned short>(stream, m_adjustment);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_build_building::t_editor_script_build_building(std::streambuf& stream, int version)
{
	try
	{
		m_building = static_cast<t_town_building>(get<unsigned char>(stream));
		if (m_building < k_building_village_hall || m_building >= k_town_building_count)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

bool t_editor_script_build_building::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_building);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_script_combat::t_editor_script_combat(
	t_script_army_target target, t_editor_army_troops const& opponents, std::auto_ptr<t_editor_script_action> true_subaction,
	std::auto_ptr<t_editor_script_action> false_subaction)
	: t_editor_script_branch_action_base(true_subaction, false_subaction), m_target(target), m_opponents(opponents)
{
}

t_editor_script_combat::t_editor_script_combat(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
	if (!m_opponents.read(stream) || !t_editor_script_branch_action_base::read(stream, version))
		throw t_failed_to_read_script_action();
}

void t_editor_script_combat::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_branch_action_base::export_text(stream);
	::export_text(stream, m_opponents);
}

bool t_editor_script_combat::has_text() const
{
	return t_editor_script_action::has_text()
	    || t_editor_script_branch_action_base::has_text()
	    || ::has_text(m_opponents);
}

void t_editor_script_combat::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_branch_action_base::import_text(stream);
		::import_text(stream, m_opponents);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_combat, t_base_error>();
	}
}

bool t_editor_script_combat::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return m_opponents.write(stream) && t_editor_script_branch_action_base::write(stream);
}
