// The dialogs, the menu, the shortcuts and the toolbar of the original editor, and the words for its commands: up to
// the line end for the status bar, and behind it for the toolbar.
//
// Written by tools/editor_layouts.py from the resources of the engine branch. Do not edit it: change the script.
#include "precompiled.h"

#include "editor_layout.h"

namespace
{
	using namespace dialogs;

	ControlTemplate const aboutbox[] = {
		{ Kind::Picture, IDR_MAINFRAME, { 11, 17, 20, 20 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 40, 7, 131, 16 }, kGroupStart, "%text" },
		{ Kind::Text, IDC_STATIC, { 40, 25, 131, 16 }, kGroupStart, "%copyright" },
		{ Kind::PushButton, IDOK, { 178, 7, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
	};

	ControlTemplate const new_campaign[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 143, 40 }, 0, "%type_label" },
		{ Kind::RadioButton, IDC_NEW_CAMPAIGN_SINGLE_SCENARIO, { 15, 17, 127, 10 }, kGroupStart, "%single_scenario" },
		{ Kind::RadioButton, IDC_NEW_CAMPAIGN_MULTI_SCENARIO, { 15, 30, 127, 10 }, 0, "%multi_scenario" },
		{ Kind::Group, IDC_STATIC, { 7, 51, 143, 40 }, kGroupStart, "%map_size" },
		{ Kind::RadioButton, IDC_NEW_MAP_SMALL, { 15, 61, 60, 10 }, kGroupStart, "%small" },
		{ Kind::RadioButton, IDC_NEW_MAP_MEDIUM, { 15, 74, 60, 10 }, 0, "%medium" },
		{ Kind::RadioButton, IDC_NEW_MAP_LARGE, { 82, 61, 60, 10 }, 0, "%large" },
		{ Kind::RadioButton, IDC_NEW_MAP_EXTRA_LARGE, { 82, 74, 60, 10 }, 0, "%extra_large" },
		{ Kind::CheckBox, IDC_NEW_MAP_TWO_LEVEL, { 7, 95, 143, 10 }, kGroupStart | kTabStop, "%two_level" },
		{ Kind::PushButton, IDOK, { 157, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 157, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const object_palettes[] = {
		{ Kind::PushButton, IDC_RESET_PALETTES, { 7, 7, 50, 14 }, 0, "%reset_button" },
		{ Kind::List, IDC_PALETTE_GROUPS, { 7, 27, 115, 147 }, 0, "" },
		{ Kind::List, IDC_PALETTES, { 129, 27, 115, 147 }, 0, "" },
	};

	ControlTemplate const edit_object_palette[] = {
		{ Kind::Table, IDC_ADV_OBJECT_MODELS, { 7, 7, 115, 191 }, kTabStop | kNoHeadings, "List1" },
		{ Kind::Text, IDC_PALETTE_PANE, { 130, 7, 115, 191 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDCLOSE, { 195, 205, 50, 14 }, kDefault, "%close_button" },
	};

	ControlTemplate const terrain_tool[] = {
		{ Kind::Text, IDC_TERRAIN_TYPE_LABEL, { 0, 0, 100, 8 }, kGroupStart, "%terrain_type_label" },
		{ Kind::Combo, IDC_TERRAIN_TYPE, { 0, 10, 100, 300 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 0, 26, 100, 61 }, 0, "%brush_size_label" },
		{ Kind::RadioButton, IDC_SMALL_BRUSH, { 6, 36, 88, 10 }, kGroupStart, "%small_brush" },
		{ Kind::RadioButton, IDC_MEDIUM_BRUSH, { 6, 48, 88, 10 }, 0, "%medium_brush" },
		{ Kind::RadioButton, IDC_LARGE_BRUSH, { 6, 60, 88, 10 }, 0, "%large_brush" },
		{ Kind::RadioButton, IDC_EXTRA_LARGE_BRUSH, { 6, 72, 88, 10 }, 0, "%extra_large_brush" },
	};

	ControlTemplate const elevation_tool[] = {
		{ Kind::Group, IDC_STATIC, { 0, 0, 100, 34 }, 0, "%brush_size" },
		{ Kind::Text, IDC_STATIC, { 3, 9, 46, 8 }, kGroupStart, "%small_brush" },
		{ Kind::Text, IDC_STATIC, { 51, 9, 46, 8 }, kGroupStart | kRightAligned, "%large_brush" },
		{ Kind::Slider, IDC_ELEVATION_BRUSH_SIZE, { 3, 17, 94, 15 }, kTabStop, "Slider1" },
		{ Kind::Group, IDC_STATIC, { 0, 36, 100, 34 }, 0, "%max_distance" },
		{ Kind::Text, IDC_STATIC, { 3, 46, 46, 8 }, kGroupStart, "%small_distance" },
		{ Kind::Text, IDC_STATIC, { 51, 46, 46, 8 }, kGroupStart | kRightAligned, "%unlimited_distance" },
		{ Kind::Slider, IDC_ELEVATION_DISTANCE, { 3, 54, 94, 15 }, kTabStop, "Slider1" },
	};

	ControlTemplate const shrine_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%spells_label" },
		{ Kind::CheckList, IDC_SPELLS, { 7, 17, 115, 114 }, kSorted, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const ownable_properties[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 91, 98 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 105, 7, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 105, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const town_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 55, 8 }, kGroupStart | kRightAligned, "%alignment_label" },
		{ Kind::Text, IDC_ALIGNMENT, { 69, 7, 154, 8 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 20, 55, 8 }, kGroupStart | kRightAligned, "%owner_label" },
		{ Kind::Combo, IDC_OWNER, { 69, 18, 90, 100 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 36, 55, 8 }, kGroupStart | kRightAligned, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 69, 33, 90, 14 }, 0, "" },
		{ Kind::CheckBox, IDC_CUSTOM_TOWN_NAME, { 166, 35, 57, 10 }, kTabStop, "%custom_name" },
		{ Kind::Group, IDC_STATIC, { 7, 50, 216, 107 }, 0, "%garrison_label" },
		{ Kind::CheckBox, IDC_CUSTOM_TOWN_GARRISON, { 15, 61, 200, 10 }, kTabStop, "%custom_garrison" },
		{ Kind::Text, IDC_PANE, { 15, 73, 200, 77 }, kGroupStart | kFrame, "" },
		{ Kind::CheckBox, IDC_LINK_TOWN_TO_PLAYER, { 10, 165, 210, 10 }, kTabStop, "%link_to_player" },
		{ Kind::Combo, IDC_LINK_PLAYER_COLOR, { 20, 175, 145, 70 }, 0, "" },
	};

	ControlTemplate const select_spell[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%spells_label" },
		{ Kind::List, IDC_SPELLS, { 7, 17, 115, 101 }, kSorted, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const create_artifact[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%artifacts_label" },
		{ Kind::List, IDC_ARTIFACT_LIST, { 7, 17, 115, 101 }, kSorted, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Text, IDC_CREATE_ARTIFACT_AMOUNT_LABEL, { 10, 125, 15, 10 }, kHidden | kGroupStart, "%amount_label" },
		{ Kind::Edit, IDC_CREATE_ARTIFACT_AMOUNT, { 30, 125, 50, 12 }, kHidden | kDigits, "" },
	};

	ControlTemplate const creature_stack_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 9, 50, 8 }, kGroupStart | kRightAligned, "%type_label" },
		{ Kind::Combo, IDC_CREATURE_TYPE, { 64, 7, 119, 96 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 7, 25, 50, 8 }, kGroupStart | kRightAligned, "%quantity_label" },
		{ Kind::Edit, IDC_CREATURE_QUANTITY, { 64, 22, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_CREATURE_QUANTITY_SPIN, { 95, 22, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::CheckBox, IDC_CREATURE_CUSTOM_QUANTITY, { 108, 24, 75, 10 }, kTabStop, "%custom_quantity" },
		{ Kind::Group, IDC_STATIC, { 7, 39, 176, 98 }, 0, "%artifacts_label" },
		{ Kind::Text, IDC_PANE, { 15, 51, 160, 78 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 190, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 190, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const artifact_backpack[] = {
		{ Kind::List, IDC_ARTIFACT_LIST, { 0, 0, 160, 60 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 64, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 55, 64, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 110, 64, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const army_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 216, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 28, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 83, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 138, 62, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const hero_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 9, 55, 8 }, kGroupStart | kRightAligned, "%base_class_label" },
		{ Kind::Combo, IDC_HERO_CLASS, { 69, 7, 90, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 23, 55, 8 }, kGroupStart | kRightAligned, "%actual_class_label" },
		{ Kind::Text, IDC_ACTUAL_CLASS, { 69, 23, 154, 8 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 37, 55, 8 }, kGroupStart | kRightAligned, "%gender_label" },
		{ Kind::Combo, IDC_GENDER, { 69, 35, 90, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 65, 55, 8 }, kGroupStart | kRightAligned, "%portrait_label" },
		{ Kind::Picture, IDC_PORTRAIT, { 69, 52, 38, 35 }, kGroupStart | kFrame, "" },
		{ Kind::Spin, IDC_PORTRAIT_SPIN, { 107, 52, 9, 35 }, 0, "Spin1" },
		{ Kind::CheckBox, IDC_CUSTOM_PORTRAIT, { 123, 64, 100, 10 }, kTabStop, "%custom_portrait" },
		{ Kind::CheckBox, IDC_CUSTOM_HERO_NAME, { 69, 91, 154, 10 }, kTabStop, "%custom_name" },
		{ Kind::Text, IDC_STATIC, { 7, 99, 55, 8 }, kGroupStart | kRightAligned, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 69, 101, 154, 14 }, 0, "" },
		{ Kind::CheckBox, IDC_CUSTOM_BIOGRAPHY, { 69, 119, 154, 10 }, kTabStop, "%custom_biography" },
		{ Kind::Text, IDC_STATIC, { 7, 151, 55, 8 }, kGroupStart | kRightAligned, "%biography_label" },
		{ Kind::Edit, IDC_BIOGRAPHY, { 69, 129, 154, 62 }, kLines, "" },
	};

	ControlTemplate const hero_artifacts[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 216, 97 }, 0, "%equipped_label" },
		{ Kind::List, IDC_EQUIPPED_ARTIFACTS, { 15, 19, 200, 60 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 35, 83, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 90, 83, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 145, 83, 50, 14 }, 0, "%remove_all_button" },
		{ Kind::Group, IDC_STATIC, { 7, 107, 216, 97 }, 0, "%backpack_label" },
		{ Kind::Text, IDC_PANE, { 15, 119, 200, 78 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const hero_backpack[] = {
		{ Kind::List, IDC_ARTIFACT_LIST, { 0, 0, 200, 60 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 20, 64, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 64, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 64, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const hero_skills[] = {
		{ Kind::Text, IDC_STATIC, { 7, 10, 70, 8 }, kGroupStart | kRightAligned, "%exp_level_label" },
		{ Kind::Edit, IDC_EXP_LEVEL, { 84, 7, 25, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_EXP_LEVEL_SPIN, { 99, 7, 10, 14 }, kInsideEdit, "Spin1" },
		{ Kind::CheckBox, IDC_CUSTOM_EXP_LEVEL, { 116, 9, 107, 10 }, kTabStop, "%custom_exp_level" },
		{ Kind::Group, IDC_STATIC, { 7, 25, 216, 178 }, 0, "%skills_label" },
		{ Kind::CheckBox, IDC_CUSTOM_HERO_SKILLS, { 15, 36, 200, 10 }, kTabStop, "%custom_skills" },
		{ Kind::List, IDC_HERO_SKILLS, { 15, 48, 200, 130 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 15, 182, 47, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 66, 182, 47, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 117, 182, 47, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 168, 182, 47, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const select_skill[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%skill_label" },
		{ Kind::List, IDC_SELECT_SKILL_SKILLS, { 7, 17, 115, 99 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 129, 41, 85, 75 }, 0, "%mastery_label" },
		{ Kind::RadioButton, IDC_SELECT_SKILL_BASIC, { 137, 52, 70, 10 }, kGroupStart, "%basic" },
		{ Kind::RadioButton, 1069, { 137, 64, 70, 10 }, 0, "%advanced" },
		{ Kind::RadioButton, 1070, { 137, 76, 70, 10 }, 0, "%expert" },
		{ Kind::RadioButton, 1071, { 137, 88, 70, 10 }, 0, "%master" },
		{ Kind::RadioButton, 1072, { 137, 100, 70, 10 }, 0, "%grandmaster" },
		{ Kind::PushButton, IDOK, { 164, 7, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 164, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const hero_spells[] = {
		{ Kind::CheckList, IDC_HERO_SPELLS, { 7, 7, 216, 196 }, kSorted | kColumns, "" },
	};

	ControlTemplate const hero_bonuses[] = {
		{ Kind::Text, IDC_STATIC, { 7, 10, 70, 8 }, kGroupStart | kRightAligned, "%damage_label" },
		{ Kind::Text, IDC_STATIC, { 80, 10, 8, 8 }, kGroupStart | kCentered, "+" },
		{ Kind::Edit, IDC_DAMAGE_BONUS, { 88, 7, 25, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_DAMAGE_BONUS_SPIN, { 104, 7, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 7, 28, 70, 8 }, kGroupStart | kRightAligned, "%hit_point_label" },
		{ Kind::Text, IDC_STATIC, { 80, 28, 8, 8 }, kGroupStart | kCentered, "+" },
		{ Kind::Edit, IDC_HIT_POINT_BONUS, { 88, 25, 25, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_HIT_POINT_BONUS_SPIN, { 104, 25, 9, 14 }, kInsideEdit, "Spin2" },
		{ Kind::Text, IDC_STATIC, { 7, 46, 70, 8 }, kGroupStart | kRightAligned, "%spell_point_label" },
		{ Kind::Text, IDC_STATIC, { 80, 46, 8, 8 }, kGroupStart | kCentered, "+" },
		{ Kind::Edit, IDC_SPELL_POINT_BONUS, { 88, 43, 25, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_SPELL_POINT_BONUS_SPIN, { 104, 43, 9, 14 }, kInsideEdit, "Spin3" },
		{ Kind::Text, IDC_STATIC, { 7, 64, 70, 8 }, kGroupStart | kRightAligned, "%speed_label" },
		{ Kind::Text, IDC_STATIC, { 80, 64, 8, 8 }, kGroupStart | kCentered, "+" },
		{ Kind::Edit, IDC_SPEED_BONUS, { 88, 61, 25, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_SPEED_BONUS_SPIN, { 104, 61, 9, 14 }, kInsideEdit, "Spin4" },
	};

	ControlTemplate const army_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 9, 65, 8 }, kGroupStart, "%owner_label" },
		{ Kind::Combo, IDC_OWNER, { 79, 7, 90, 100 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 24, 65, 8 }, kGroupStart, "%ship_alignment_label" },
		{ Kind::Combo, IDC_SHIP_ALIGNMENT, { 79, 22, 90, 100 }, 0, "" },
		{ Kind::Text, IDC_PANE, { 7, 41, 216, 77 }, kGroupStart | kFrame, "" },
		{ Kind::Text, IDC_ARMY_PATROL_INFO_PANE, { 7, 122, 216, 67 }, kGroupStart | kFrame, "" },
		{ Kind::CheckBox, IDC_GIVE_STARTING_TROOPS, { 15, 195, 135, 10 }, kTabStop, "%give_starting_troops_label" },
	};

	ControlTemplate const town_buildings[] = {
		{ Kind::CheckBox, IDC_CUSTOM_BUILDINGS, { 7, 7, 60, 10 }, kTabStop, "%custom_buildings" },
		{ Kind::CheckBox, IDC_HAS_FORT, { 74, 7, 149, 10 }, kTabStop, "%has_fort" },
		{ Kind::Tree, IDC_BUILDING_TREE, { 7, 19, 216, 168 }, kTabStop | kThreeStates, "Tree1" },
	};

	ControlTemplate const town_spells[] = {
		{ Kind::Combo, IDC_MAGE_GUILD_BUILDING, { 7, 7, 100, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 114, 9, 45, 8 }, kGroupStart | kRightAligned, "%spell_level_label" },
		{ Kind::Combo, IDC_SPELL_LEVEL, { 166, 7, 25, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 23, 216, 1 }, kGroupStart, "" },
		{ Kind::Line, IDC_STATIC, { 114, 28, 1, 159 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 28, 100, 8 }, kGroupStart, "%required_spells_label" },
		{ Kind::CheckList, IDC_REQUIRED_SPELLS, { 7, 38, 100, 149 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 122, 28, 101, 8 }, kGroupStart, "%potential_spells_label" },
		{ Kind::CheckList, IDC_POTENTIAL_SPELLS, { 122, 38, 101, 149 }, kSorted, "" },
	};

	ControlTemplate const create_boolean_expression[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 131 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 118, 142, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 173, 142, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const binary_expression[] = {
		{ Kind::Edit, IDC_LEFT_EXPRESSION, { 0, 0, 161, 39 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_LEFT_EXPRESSION, { 166, 12, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::Text, IDC_EXPRESSION_OPERATOR, { 0, 43, 161, 8 }, kGroupStart | kCentered, "" },
		{ Kind::Edit, IDC_RIGHT_EXPRESSION, { 0, 55, 161, 39 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_RIGHT_EXPRESSION, { 166, 67, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const unary_expression[] = {
		{ Kind::Text, IDC_EXPRESSION_OPERATOR, { 0, 0, 160, 8 }, kGroupStart | kCentered, "" },
		{ Kind::Edit, IDC_SUBEXPRESSION, { 0, 12, 160, 82 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_SUBEXPRESSION, { 166, 46, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const script_variable[] = {
		{ Kind::Combo, IDC_VARIABLE_NAME, { 0, 10, 216, 96 }, kTyped | kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 0, 0, 215, 8 }, kGroupStart, "%name" },
	};

	ControlTemplate const numeric_literal[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 215, 8 }, kGroupStart, "%number" },
		{ Kind::Edit, IDC_LITERAL, { 0, 10, 60, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_LITERAL_SPIN, { 50, 10, 10, 14 }, kInsideEdit, "Spin1" },
		{ Kind::CheckBox, IDC_NEGATIVE, { 65, 12, 150, 10 }, kTabStop, "%negative" },
	};

	ControlTemplate const create_script_action[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 185 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 118, 196, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 173, 196, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const script_conditional[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 161, 8 }, kGroupStart, "%if" },
		{ Kind::Edit, IDC_SCRIPT_CONDITION, { 0, 10, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_SCRIPT_CONDITION, { 166, 23, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::Text, IDC_STATIC, { 0, 52, 161, 8 }, kGroupStart, "%then" },
		{ Kind::Edit, IDC_TRUE_SUBACTION, { 0, 62, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_TRUE_SUBACTION, { 166, 75, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::Text, IDC_STATIC, { 0, 104, 161, 8 }, kGroupStart, "%else" },
		{ Kind::Edit, IDC_FALSE_SUBACTION, { 0, 114, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_FALSE_SUBACTION, { 166, 127, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const script_simple_player_action[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 215, 8 }, kGroupStart, "%player" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 215, 96 }, 0, "" },
	};

	ControlTemplate const script_question[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 161, 8 }, kGroupStart, "%ask" },
		{ Kind::Edit, IDC_SCRIPT_QUESTION, { 0, 10, 161, 40 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 0, 52, 161, 8 }, kGroupStart, "%if_yes" },
		{ Kind::Edit, IDC_TRUE_SUBACTION, { 0, 62, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_TRUE_SUBACTION, { 166, 75, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::Text, IDC_STATIC, { 0, 104, 161, 8 }, kGroupStart, "%if_no" },
		{ Kind::Edit, IDC_FALSE_SUBACTION, { 0, 114, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_FALSE_SUBACTION, { 166, 127, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const script_set_variable[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_VARIABLE_NAME, { 0, 10, 215, 96 }, kTyped | kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 161, 8 }, kGroupStart, "%new" },
		{ Kind::Edit, IDC_VARIABLE_EXPRESSION, { 0, 36, 161, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_VARIABLE_EXPRESSION, { 166, 49, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const script_set_condition_text[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 215, 8 }, kGroupStart, "%player" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 215, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 215, 8 }, kGroupStart, "%new" },
		{ Kind::Edit, IDC_SCRIPT_PLAYER_MESSAGE, { 0, 36, 215, 40 }, kLines | kEnterIsText, "" },
	};

	ControlTemplate const script_sequence[] = {
		{ Kind::List, IDC_SCRIPT_SUBACTIONS, { 0, 0, 216, 136 }, kTallItems, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 28, 139, 50, 14 }, 0, "%new" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 83, 139, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 138, 139, 50, 14 }, 0, "%remove" },
	};

	ControlTemplate const hero_events[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%category_label" },
		{ Kind::Combo, IDC_EVENT_CATEGORY, { 7, 17, 216, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 34, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 7, 39, 216, 164 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const hero_timed_event_list[] = {
		{ Kind::List, IDC_TIMED_EVENT_LIST, { 0, 0, 216, 148 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 150, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 55, 150, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 150, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 165, 150, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const town_events[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%category_label" },
		{ Kind::Combo, IDC_EVENT_CATEGORY, { 7, 17, 216, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 34, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 7, 40, 216, 147 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const town_timed_event_list[] = {
		{ Kind::List, IDC_TIMED_EVENT_LIST, { 0, 0, 216, 131 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 1, 133, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 57, 133, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 111, 133, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 133, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const script_display_text[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%message" },
		{ Kind::Edit, IDC_SCRIPT_DISPLAY_TEXT, { 0, 10, 216, 65 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 0, 79, 216, 8 }, kGroupStart, "%subtractions" },
		{ Kind::List, IDC_SCRIPT_SUBACTIONS, { 0, 89, 216, 48 }, kTallItems, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 28, 139, 50, 14 }, 0, "%new" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 83, 139, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 138, 139, 50, 14 }, 0, "%remove" },
	};

	ControlTemplate const script_artifact_action[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%artifacts" },
		{ Kind::Text, IDC_PANE, { 0, 36, 216, 117 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const script_artifact_list[] = {
		{ Kind::List, IDC_ARTIFACT_LIST, { 0, 0, 216, 99 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 27, 103, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 82, 103, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 137, 103, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const script_adjust_hero_attribute[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 40, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 30, 36, 10, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Group, IDC_STATIC, { 47, 26, 100, 37 }, 0, "%duration" },
		{ Kind::RadioButton, IDC_SCRIPT_NEXT_BATTLE, { 52, 36, 90, 10 }, kGroupStart, "%next_battle" },
		{ Kind::RadioButton, IDC_SCRIPT_PERMANENT, { 52, 48, 90, 10 }, 0, "%permanent" },
	};

	ControlTemplate const script_adjust_luck_or_morale[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 30, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_material_action[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 31, 36, 8 }, kGroupStart | kRightAligned, "%gold" },
		{ Kind::Edit, IDC_SCRIPT_GOLD, { 42, 28, 50, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_GOLD_SPIN, { 83, 28, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 0, 49, 36, 8 }, kGroupStart | kRightAligned, "%wood" },
		{ Kind::Edit, IDC_SCRIPT_WOOD, { 42, 46, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_WOOD_SPIN, { 73, 46, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 0, 67, 36, 8 }, kGroupStart | kRightAligned, "%ore" },
		{ Kind::Edit, IDC_SCRIPT_ORE, { 42, 64, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ORE_SPIN, { 73, 64, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 0, 85, 36, 8 }, kGroupStart | kRightAligned, "%ore" },
		{ Kind::Edit, IDC_SCRIPT_CRYSTAL, { 42, 82, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_CRYSTAL_SPIN, { 73, 82, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 108, 31, 36, 8 }, kGroupStart | kRightAligned, "%sulfur" },
		{ Kind::Edit, IDC_SCRIPT_SULFUR, { 150, 28, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_SULFUR_SPIN, { 182, 28, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 108, 49, 36, 8 }, kGroupStart | kRightAligned, "%mercury" },
		{ Kind::Edit, IDC_SCRIPT_MERCURY, { 150, 46, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_MERCURY_SPIN, { 181, 46, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 108, 67, 36, 8 }, kGroupStart | kRightAligned, "%gems" },
		{ Kind::Edit, IDC_SCRIPT_GEMS, { 150, 64, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_GEMS_SPIN, { 181, 64, 9, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_give_spell[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%spell" },
		{ Kind::Combo, IDC_SCRIPT_SPELL, { 0, 36, 216, 96 }, kSorted, "" },
	};

	ControlTemplate const script_increase_cur_movement[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 40, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 30, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 20, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_adjust_cur_spell_points[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 30, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_increase_experience[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 50, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 40, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_increase_experience_level[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 30, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 20, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_change_owner[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%select" },
		{ Kind::Combo, IDC_SCRIPT_OWNER, { 0, 10, 216, 96 }, 0, "" },
	};

	ControlTemplate const script_increase_skill[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%skill" },
		{ Kind::Combo, IDC_SCRIPT_SKILL, { 0, 35, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 51, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 61, 25, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 15, 61, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_give_skill[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%skill" },
		{ Kind::Combo, IDC_SCRIPT_SKILL, { 0, 35, 216, 96 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 0, 51, 156, 49 }, 0, "%mastery" },
		{ Kind::RadioButton, IDC_MASTERY_BASIC, { 6, 61, 70, 10 }, kGroupStart, "%basic" },
		{ Kind::RadioButton, IDC_MASTERY_ADVANCED, { 6, 73, 70, 10 }, 0, "%advanced" },
		{ Kind::RadioButton, IDC_MASTERY_EXPERT, { 6, 85, 70, 10 }, 0, "%expert" },
		{ Kind::RadioButton, IDC_MASTERY_MASTER, { 80, 61, 70, 10 }, 0, "%master" },
		{ Kind::RadioButton, IDC_MASTERY_GRANDMASTER, { 80, 73, 70, 10 }, 0, "%grandmaster" },
	};

	ControlTemplate const script_creature_action[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%type" },
		{ Kind::Combo, IDC_CREATURE_TYPE, { 0, 35, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 51, 216, 8 }, kGroupStart, "%quantity" },
		{ Kind::Edit, IDC_CREATURE_QUANTITY, { 0, 61, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_CREATURE_QUANTITY_SPIN, { 30, 61, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const map_properties_events[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%category" },
		{ Kind::Combo, IDC_EVENT_CATEGORY, { 7, 17, 216, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 34, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 7, 40, 216, 123 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const timed_event_list[] = {
		{ Kind::List, IDC_TIMED_EVENT_LIST, { 0, 0, 216, 106 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 108, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 55, 108, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 108, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 165, 108, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const gateway_properties[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 117, 54 }, 0, "%name" },
		{ Kind::RadioButton, IDC_RANDOM_NAME, { 14, 16, 103, 10 }, kGroupStart, "%random" },
		{ Kind::RadioButton, IDC_CUSTOM_NAME, { 14, 28, 103, 10 }, 0, "%custom" },
		{ Kind::Edit, IDC_NAME, { 14, 40, 103, 14 }, kGroupStart, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const deletion_marker_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 172, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_DELETION_MARKER_NAME, { 7, 17, 172, 96 }, kTyped | kSorted, "" },
		{ Kind::PushButton, IDOK, { 40, 34, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 95, 34, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const script_delete_adv_objects[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_SCRIPT_DELETION_MARKER_NAME, { 0, 10, 216, 96 }, kTyped | kSorted, "" },
	};

	ControlTemplate const random_number[] = {
		{ Kind::Text, IDC_STATIC, { 0, 3, 55, 8 }, kGroupStart, "%min" },
		{ Kind::Edit, IDC_RANDOM_MIN, { 60, 0, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_RANDOM_MIN_SPIN, { 90, 0, 10, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 0, 19, 55, 8 }, kGroupStart, "%max" },
		{ Kind::Edit, IDC_RANDOM_MAX, { 60, 16, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_RANDOM_MAX_SPIN, { 90, 16, 10, 14 }, kInsideEdit, "Spin2" },
	};

	ControlTemplate const hero_named_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 148 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 150, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 55, 150, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 150, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 165, 150, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const town_named_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 131 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 1, 133, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 57, 133, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 111, 133, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 133, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const script_trigger_event[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_EVENT_NAME, { 0, 10, 216, 96 }, kTyped | kSorted, "" },
	};

	ControlTemplate const named_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 106 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 108, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 55, 108, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 108, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 165, 108, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const can_give_skill[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%skill" },
		{ Kind::Combo, IDC_SCRIPT_SKILL, { 0, 35, 216, 96 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 0, 51, 156, 49 }, 0, "%mastery" },
		{ Kind::RadioButton, IDC_MASTERY_BASIC, { 6, 61, 70, 10 }, kGroupStart, "%basic" },
		{ Kind::RadioButton, IDC_MASTERY_ADVANCED, { 6, 73, 70, 10 }, 0, "%advanced" },
		{ Kind::RadioButton, IDC_MASTERY_EXPERT, { 6, 85, 70, 10 }, 0, "%expert" },
		{ Kind::RadioButton, IDC_MASTERY_MASTER, { 80, 61, 70, 10 }, 0, "%master" },
		{ Kind::RadioButton, IDC_MASTERY_GRANDMASTER, { 80, 73, 70, 10 }, 0, "%grandmaster" },
	};

	ControlTemplate const simple_targeted_expression[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
	};

	ControlTemplate const targeted_alignment_expression[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%alignment" },
		{ Kind::Combo, IDC_SCRIPT_ALIGNMENT, { 0, 35, 216, 96 }, 0, "" },
	};

	ControlTemplate const script_player_is_color[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%color" },
		{ Kind::Combo, IDC_SCRIPT_PLAYER_COLOR, { 0, 35, 216, 96 }, 0, "" },
	};

	ControlTemplate const targeted_hero_expression[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_HERO_NAME, { 0, 36, 216, 96 }, kTyped | kSorted, "" },
	};

	ControlTemplate const player_owns_town[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_SCRIPT_TOWN_NAME, { 0, 36, 216, 96 }, kTyped | kSorted, "" },
	};

	ControlTemplate const creatures_in_army[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%type" },
		{ Kind::Combo, IDC_CREATURE_TYPE, { 0, 35, 216, 96 }, 0, "" },
	};

	ControlTemplate const hero_skill_mastery[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%skill" },
		{ Kind::Combo, IDC_SCRIPT_SKILL, { 0, 35, 216, 96 }, 0, "" },
	};

	ControlTemplate const material_quantity[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%type" },
		{ Kind::Combo, IDC_SCRIPT_MATERIAL, { 0, 35, 216, 96 }, 0, "" },
	};

	ControlTemplate const specific_hero_expression[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_HERO_NAME, { 0, 10, 216, 96 }, kTyped | kSorted, "" },
	};

	ControlTemplate const has_artifact[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 0, 26, 216, 41 }, 0, "%artifact" },
		{ Kind::Text, IDC_SCRIPT_ARTIFACT, { 7, 36, 202, 8 }, kGroupStart, "" },
		{ Kind::PushButton, IDC_CHANGE_SCRIPT_ARTIFACT, { 7, 46, 50, 14 }, 0, "%change" },
	};

	ControlTemplate const script_adjust_population[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%dwelling" },
		{ Kind::Combo, IDC_SCRIPT_DWELLING, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 30, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const script_build_building[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%select" },
		{ Kind::Combo, IDC_SCRIPT_BUILDING, { 0, 10, 216, 96 }, 0, "" },
	};

	ControlTemplate const script_combat[] = {
		{ Kind::Text, IDC_PANE, { 7, 19, 202, 128 }, kGroupStart | kFrame, "" },
		{ Kind::TabStrip, IDC_SCRIPT_COMBAT_TABS, { 0, 0, 216, 154 }, 0, "Tab1" },
	};

	ControlTemplate const script_combat_target[] = {
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 0, 202, 96 }, 0, "" },
	};

	ControlTemplate const script_combat_troops[] = {
		{ Kind::Text, IDC_PANE, { 1, 0, 200, 77 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const script_combat_subactions[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 147, 8 }, kGroupStart, "%victorious" },
		{ Kind::Edit, IDC_TRUE_SUBACTION, { 0, 10, 147, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_TRUE_SUBACTION, { 152, 23, 50, 14 }, 0, "%edit_button_no_hot_key" },
		{ Kind::Text, IDC_STATIC, { 0, 52, 147, 8 }, kGroupStart, "%defeated" },
		{ Kind::Edit, IDC_FALSE_SUBACTION, { 0, 62, 147, 40 }, kLines | kReadOnly, "" },
		{ Kind::PushButton, IDC_EDIT_FALSE_SUBACTION, { 152, 74, 50, 14 }, 0, "%edit_button_no_hot_key" },
	};

	ControlTemplate const script_action_pane[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%action_type" },
		{ Kind::Combo, IDC_ACTION_TYPE, { 0, 10, 216, 96 }, kSorted, "" },
		{ Kind::Line, IDC_STATIC, { 0, 26, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 0, 31, 216, 154 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const event_script[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 185 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const town_built_in_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 35 }, 0, "" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 0, 37, 50, 14 }, 0, "%edit_button" },
	};

	ControlTemplate const hero_built_in_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 27 }, 0, "" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 0, 29, 50, 14 }, 0, "%edit_button" },
	};

	ControlTemplate const ownable_timed_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 35, 72, 41 }, 0, "%first_occurrence_label" },
		{ Kind::Text, IDC_STATIC, { 15, 48, 25, 8 }, kGroupStart, "%day_label" },
		{ Kind::Edit, IDC_FIRST_OCCURRENCE, { 42, 45, 30, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_FIRST_OCCURRENCE_SPIN, { 63, 45, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Group, IDC_STATIC, { 86, 35, 137, 41 }, 0, "%subsequent_occurrences_label" },
		{ Kind::RadioButton, IDC_NEVER_RECUR, { 94, 45, 121, 10 }, kGroupStart, "%never_recur_radio_button" },
		{ Kind::RadioButton, IDC_RECUR, { 94, 59, 45, 10 }, 0, "%recur_radio_button" },
		{ Kind::Edit, IDC_RECURRENCE_INTERVAL, { 141, 57, 30, 14 }, kGroupStart | kDigits, "" },
		{ Kind::Spin, IDC_RECURRENCE_INTERVAL_SPIN, { 162, 57, 9, 14 }, kInsideEdit, "Spin2" },
		{ Kind::Text, IDC_STATIC, { 173, 60, 42, 8 }, kGroupStart, "%days_label" },
		{ Kind::Group, IDC_STATIC, { 7, 80, 216, 69 }, 0, "%owner_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 91, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 103, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 14, 115, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 91, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 84, 103, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 91, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::CheckBox, IDC_NOBODY_CHECKBOX, { 154, 103, 63, 10 }, kTabStop, "%nobody_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 129, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 134, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 134, 97, 10 }, kTabStop, "%computer_checkbox" },
	};

	ControlTemplate const ownable_triggerable_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 35, 216, 69 }, 0, "%owner_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 46, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 58, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 14, 70, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 46, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 84, 58, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 46, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::CheckBox, IDC_NOBODY_CHECKBOX, { 154, 58, 63, 10 }, kTabStop, "%nobody_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 84, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 89, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 89, 97, 10 }, kTabStop, "%computer_checkbox" },
	};

	ControlTemplate const ownable_built_in_event[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 216, 69 }, 0, "%owner_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 18, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 30, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 14, 42, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 18, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 84, 30, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 18, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::CheckBox, IDC_NOBODY_CHECKBOX, { 154, 30, 63, 10 }, kTabStop, "%nobody_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 56, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 61, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 61, 97, 10 }, kTabStop, "%computer_checkbox" },
	};

	ControlTemplate const ownable_continuous_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 35, 216, 69 }, 0, "%owner_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 46, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 58, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 14, 70, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 46, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 84, 58, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 46, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::CheckBox, IDC_NOBODY_CHECKBOX, { 154, 58, 63, 10 }, kTabStop, "%nobody_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 84, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 89, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 89, 97, 10 }, kTabStop, "%computer_checkbox" },
		{ Kind::CheckBox, IDC_RUN_ONLY_DURING_OWNERS_TURN, { 7, 108, 216, 10 }, kTabStop, "%owners_turn_checkbox" },
	};

	ControlTemplate const global_custom_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
	};

	ControlTemplate const global_timed_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 35, 72, 41 }, 0, "%first_occurrence_label" },
		{ Kind::Text, IDC_STATIC, { 15, 48, 25, 8 }, kGroupStart, "%day_label" },
		{ Kind::Edit, IDC_FIRST_OCCURRENCE, { 42, 45, 30, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_FIRST_OCCURRENCE_SPIN, { 63, 45, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Group, IDC_STATIC, { 86, 35, 137, 41 }, 0, "%subsequent_occurrences_label" },
		{ Kind::RadioButton, IDC_NEVER_RECUR, { 94, 45, 121, 10 }, kGroupStart, "%never_recur_radio_button" },
		{ Kind::RadioButton, IDC_RECUR, { 94, 59, 45, 10 }, 0, "%recur_radio_button" },
		{ Kind::Edit, IDC_RECURRENCE_INTERVAL, { 141, 57, 30, 14 }, kGroupStart | kDigits, "" },
		{ Kind::Spin, IDC_RECURRENCE_INTERVAL_SPIN, { 162, 57, 9, 14 }, kInsideEdit, "Spin2" },
		{ Kind::Text, IDC_STATIC, { 173, 60, 42, 8 }, kGroupStart, "%days_label" },
		{ Kind::Group, IDC_STATIC, { 7, 80, 216, 57 }, 0, "%player_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 91, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 103, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 84, 91, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 103, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 154, 91, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 103, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 117, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 122, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 122, 97, 10 }, kTabStop, "%computer_checkbox" },
	};

	ControlTemplate const sign_properties[] = {
		{ Kind::PushButton, IDOK, { 64, 231, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 130, 231, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Edit, IDC_MESSAGE, { 15, 25, 215, 186 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 15, 10, 215, 10 }, kGroupStart, "%message_label" },
	};

	ControlTemplate const event_effects[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%display_message" },
		{ Kind::Edit, IDC_EVENT_MESSAGE, { 7, 17, 216, 46 }, kLines, "" },
		{ Kind::Line, IDC_STATIC, { 7, 67, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 72, 216, 8 }, kGroupStart, "%adjust_materials" },
		{ Kind::Text, IDC_STATIC, { 7, 85, 40, 8 }, kGroupStart, "%gold" },
		{ Kind::Edit, IDC_GOLD_AMOUNT, { 54, 82, 50, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_GOLD_SPIN, { 94, 82, 10, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_GOLD, { 108, 86, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_GOLD, { 136, 86, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 87, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 101, 40, 8 }, kGroupStart, "%wood" },
		{ Kind::Edit, IDC_WOOD_AMOUNT, { 64, 98, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_WOOD_SPIN, { 95, 98, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_WOOD, { 108, 102, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_WOOD, { 136, 102, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 103, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 117, 40, 8 }, kGroupStart, "%ore" },
		{ Kind::Edit, IDC_ORE_AMOUNT, { 64, 114, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_ORE_SPIN, { 95, 114, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_ORE, { 108, 118, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_ORE, { 136, 118, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 119, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 133, 40, 8 }, kGroupStart, "%crystal" },
		{ Kind::Edit, IDC_CRYSTAL_AMOUNT, { 64, 130, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_CRYSTAL_SPIN, { 95, 130, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_CRYSTAL, { 108, 134, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_CRYSTAL, { 136, 134, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 135, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 149, 40, 8 }, kGroupStart, "%sulfur" },
		{ Kind::Edit, IDC_SULFUR_AMOUNT, { 64, 146, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_SULFUR_SPIN, { 95, 146, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_SULFUR, { 108, 150, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_SULFUR, { 136, 150, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 151, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 165, 40, 8 }, kGroupStart, "%mercury" },
		{ Kind::Edit, IDC_MERCURY_AMOUNT, { 64, 162, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_MERCURY_SPIN, { 95, 162, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_MERCURY, { 108, 166, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_MERCURY, { 136, 166, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 167, 8, 8 }, kGroupStart | kCentered, "/" },
		{ Kind::Text, IDC_STATIC, { 7, 181, 40, 8 }, kGroupStart, "%gems" },
		{ Kind::Edit, IDC_GEMS_AMOUNT, { 64, 178, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_GEMS_SPIN, { 95, 178, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::RadioButton, IDC_GIVE_GEMS, { 108, 182, 20, 10 }, kGroupStart, "+" },
		{ Kind::RadioButton, IDC_TAKE_GEMS, { 136, 182, 18, 10 }, 0, "-" },
		{ Kind::Text, IDC_STATIC, { 128, 183, 8, 8 }, kGroupStart | kCentered, "/" },
	};

	ControlTemplate const school_properties[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 145, 8 }, kGroupStart, "%skills_label" },
		{ Kind::CheckList, IDC_SCHOOL_SKILLS, { 5, 17, 145, 112 }, kSorted | kColumns | kThreeStates, "" },
		{ Kind::PushButton, IDOK, { 157, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 157, 24, 50, 14 }, 0, "%cancel_button" },
		{ Kind::CheckBox, IDI_CHECK_LISTBOX_DISABLED, { 5, 135, 20, 20 }, kThreeStates | kReadOnly, "" },
		{ Kind::Text, IDC_STATIC, { 25, 135, 185, 20 }, kGroupStart | kOneLine, "%disabled_explanation" },
		{ Kind::CheckBox, IDI_CHECK_LISTBOX_UNCHECKED, { 5, 160, 20, 20 }, kThreeStates | kReadOnly, "" },
		{ Kind::Text, IDC_STATIC, { 25, 160, 185, 20 }, kGroupStart | kOneLine, "%unchecked_explanation" },
		{ Kind::CheckBox, IDI_CHECK_LISTBOX_CHECKED, { 5, 185, 20, 20 }, kThreeStates | kReadOnly, "" },
		{ Kind::Text, IDC_STATIC, { 25, 185, 185, 20 }, kGroupStart | kOneLine, "%checked_explanation" },
	};

	ControlTemplate const placed_event_trigger_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 172, 8 }, kGroupStart, "%name" },
		{ Kind::Combo, IDC_EVENT_NAME, { 7, 17, 172, 96 }, kTyped | kSorted, "" },
		{ Kind::PushButton, IDOK, { 74, 33, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 33, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const random_shrine_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%spells_label" },
		{ Kind::CheckList, IDC_SPELLS, { 7, 17, 115, 114 }, kGroupStart | kSorted, "" },
		{ Kind::Text, IDC_PANE, { 7, 134, 170, 90 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const linked_object_properties[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 170, 90 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 35, 106, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 101, 106, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const random_altar_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 170, 10 }, kGroupStart, "%type_label" },
		{ Kind::CheckList, IDC_SKILLS, { 7, 17, 170, 95 }, kSorted | kColumns, "" },
		{ Kind::Text, IDC_PANE, { 7, 115, 170, 90 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 35, 213, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 101, 213, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const global_placed_event[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 35, 216, 57 }, 0, "%player_filter_label" },
		{ Kind::CheckBox, IDC_RED_PLAYER_CHECKBOX, { 14, 46, 63, 10 }, kTabStop, "%red_player_checkbox" },
		{ Kind::CheckBox, IDC_BLUE_PLAYER_CHECKBOX, { 14, 58, 63, 10 }, kTabStop, "%blue_player_checkbox" },
		{ Kind::CheckBox, IDC_GREEN_PLAYER_CHECKBOX, { 84, 46, 63, 10 }, kTabStop, "%green_player_checkbox" },
		{ Kind::CheckBox, IDC_ORANGE_PLAYER_CHECKBOX, { 84, 58, 63, 10 }, kTabStop, "%orange_player_checkbox" },
		{ Kind::CheckBox, IDC_PURPLE_PLAYER_CHECKBOX, { 154, 46, 63, 10 }, kTabStop, "%purple_player_checkbox" },
		{ Kind::CheckBox, IDC_TEAL_PLAYER_CHECKBOX, { 154, 58, 63, 10 }, kTabStop, "%teal_player_checkbox" },
		{ Kind::Line, IDC_STATIC, { 14, 72, 202, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 14, 77, 97, 10 }, kTabStop, "%human_checkbox" },
		{ Kind::CheckBox, IDC_COMPUTER_CHECKBOX, { 120, 77, 97, 10 }, kTabStop, "%computer_checkbox" },
	};

	ControlTemplate const obelisk_marker_properties[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 95, 10 }, kGroupStart, "%radius_title" },
		{ Kind::Edit, IDC_OBELISK_MARKER_RADIUS, { 15, 15, 65, 12 }, kDigits | kRightAligned, "" },
		{ Kind::PushButton, IDOK, { 107, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 107, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const boolean_expression_pane[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%expression_type_label" },
		{ Kind::Combo, IDC_EXPRESSION_TYPE, { 0, 10, 216, 96 }, kSorted, "" },
		{ Kind::Line, IDC_STATIC, { 0, 26, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 0, 31, 216, 100 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const numeric_expression_pane[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%expression_type_label" },
		{ Kind::Combo, IDC_EXPRESSION_TYPE, { 0, 10, 216, 96 }, kSorted, "" },
		{ Kind::Line, IDC_STATIC, { 0, 26, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 0, 31, 216, 100 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const create_numeric_expression[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 131 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 118, 142, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 173, 142, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const quest_site_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 216, 14 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 35, 216, 8 }, kGroupStart, "%entry" },
		{ Kind::Edit, IDC_QUEST_LOG_ENTRY, { 7, 45, 216, 147 }, kLines | kEnterIsText, "" },
	};

	ControlTemplate const quest_site_message[] = {
		{ Kind::Edit, IDC_QUEST_MESSAGE, { 7, 7, 216, 185 }, kLines | kEnterIsText, "" },
	};

	ControlTemplate const quest_site_condition[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 185 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const quest_site_script[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 185 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const map_properties_obelisks[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 185, 10 }, kGroupStart, "%color_title" },
		{ Kind::Combo, IDC_OBELISK_COLOR, { 5, 15, 185, 75 }, 0, "" },
		{ Kind::List, IDC_REWARD_LIST, { 15, 50, 155, 100 }, 0, "" },
		{ Kind::PushButton, IDC_ADD_ARTIFACT_REWARD, { 180, 55, 50, 15 }, 0, "%add_artifact" },
		{ Kind::PushButton, IDC_ADD_MATERIAL_REWARD, { 180, 80, 50, 15 }, 0, "%add_material" },
		{ Kind::PushButton, IDC_EDIT_REWARD, { 180, 105, 50, 15 }, 0, "%edit_reward" },
		{ Kind::PushButton, IDC_DELETE_REWARD, { 180, 130, 50, 15 }, 0, "%delete_reward" },
		{ Kind::CheckBox, IDC_HAS_NEEDED_COUNT, { 5, 165, 225, 10 }, kTabStop, "%number_needed_check" },
		{ Kind::Edit, IDC_NEEDED_COUNT, { 15, 175, 45, 12 }, kDigits | kRightAligned, "" },
		{ Kind::Text, IDC_STATIC, { 60, 175, 170, 12 }, kGroupStart, "%number_needed_continued" },
		{ Kind::CheckBox, IDC_CUSTOM_REWARDS, { 5, 40, 175, 10 }, kTabStop, "%reward_checkbox" },
	};

	ControlTemplate const obelisk_material_reward[] = {
		{ Kind::PushButton, IDOK, { 130, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 130, 24, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Combo, IDC_REWARD_MATERIAL, { 5, 15, 105, 75 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 5, 5, 105, 10 }, kGroupStart, "%material_type_caption" },
		{ Kind::Text, IDC_STATIC, { 5, 50, 50, 15 }, kGroupStart, "%amount_caption" },
		{ Kind::Edit, IDC_REWARD_AMOUNT, { 55, 50, 45, 15 }, kDigits, "" },
	};

	ControlTemplate const bad_type[] = {
		{ Kind::PushButton, IDCANCEL, { 99, 131, 50, 14 }, kDefault, "%no_button" },
		{ Kind::PushButton, IDC_YES_ALL, { 165, 131, 50, 14 }, 0, "%yes_all_button" },
		{ Kind::Symbol, IDC_BAD_TYPE_ICON, { 5, 5, 16, 16 }, 0, "x" },
		{ Kind::Text, IDC_BAD_TYPE_MESSAGE, { 30, 5, 205, 110 }, kGroupStart, "" },
		{ Kind::PushButton, IDYES, { 33, 131, 50, 14 }, 0, "%yes_button" },
	};

	ControlTemplate const combat_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 200, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 20, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 62, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const town_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 200, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 20, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 62, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const army_events[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%category_label" },
		{ Kind::Combo, IDC_EVENT_CATEGORY, { 7, 17, 216, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 34, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 7, 39, 216, 150 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const army_built_in_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 27 }, 0, "" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 0, 29, 50, 14 }, 0, "%edit_button" },
	};

	ControlTemplate const army_named_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 134 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 136, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 56, 136, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 136, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 136, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const army_timed_event_list[] = {
		{ Kind::List, IDC_TIMED_EVENT_LIST, { 0, 0, 216, 134 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 136, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 55, 136, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 136, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 165, 136, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const town_skills[] = {
		{ Kind::Text, IDC_STATIC, { 10, 10, 210, 10 }, kGroupStart, "%skill_label" },
		{ Kind::CheckBox, IDC_CUSTOM_SKILLS, { 15, 20, 205, 10 }, kTabStop, "%customize" },
		{ Kind::CheckList, IDC_TOWN_SKILLS, { 15, 35, 205, 155 }, kColumns | kThreeStates, "" },
	};

	ControlTemplate const map_properties_general[] = {
		{ Kind::Text, IDC_STATIC, { 7, 2, 225, 8 }, kGroupStart, "%map_name_label" },
		{ Kind::Edit, IDC_NAME, { 7, 12, 225, 15 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 31, 225, 35 }, kGroupStart, "%map_difficulty_label" },
		{ Kind::RadioButton, IDC_MAP_DIFFICULTY, { 14, 41, 65, 10 }, kGroupStart, "%easy_diff" },
		{ Kind::RadioButton, 1288, { 14, 51, 65, 10 }, 0, "%normal_diff" },
		{ Kind::RadioButton, 1289, { 86, 41, 65, 10 }, 0, "%hard_diff" },
		{ Kind::RadioButton, 1290, { 86, 51, 65, 10 }, 0, "%expert_diff" },
		{ Kind::RadioButton, 1291, { 158, 41, 65, 10 }, 0, "%impossible_diff" },
		{ Kind::Text, IDC_STATIC, { 7, 70, 225, 8 }, kGroupStart, "%map_description_label" },
		{ Kind::Edit, IDC_MAP_DESCRIPTION, { 7, 80, 225, 50 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 7, 134, 225, 8 }, kGroupStart, "%carryover_description_label" },
		{ Kind::Edit, IDC_CARRYOVER_DESCRIPTION, { 7, 144, 225, 50 }, kLines | kEnterIsText, "" },
		{ Kind::CheckBox, IDC_MULTIPLAYER, { 7, 195, 220, 10 }, kTabStop, "%intended_for_multiplayer" },
	};

	ControlTemplate const ownable_owner[] = {
		{ Kind::Group, IDC_STATIC, { 0, 0, 91, 98 }, kGroupStart, "%owner_label" },
		{ Kind::RadioButton, IDC_OWNER_NO_PLAYER, { 8, 10, 75, 10 }, kGroupStart, "%no_player" },
		{ Kind::RadioButton, IDC_OWNER_RED, { 8, 22, 75, 8 }, 0, "" },
		{ Kind::RadioButton, IDC_OWNER_BLUE, { 8, 34, 75, 8 }, 0, "" },
		{ Kind::RadioButton, IDC_OWNER_GREEN, { 8, 46, 75, 8 }, 0, "" },
		{ Kind::RadioButton, IDC_OWNER_ORANGE, { 8, 58, 75, 8 }, 0, "" },
		{ Kind::RadioButton, IDC_OWNER_PURPLE, { 8, 70, 75, 8 }, 0, "" },
		{ Kind::RadioButton, IDC_OWNER_TEAL, { 8, 82, 75, 8 }, 0, "" },
	};

	ControlTemplate const ownable_scriptable_general[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 132 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const ownable_scriptable_events[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 216, 132 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const map_properties_player[] = {
		{ Kind::Text, IDC_CHOICE_PLAYER_LABEL, { 10, 10, 70, 15 }, kGroupStart, "%player_label" },
		{ Kind::Combo, IDC_CHOICE_PLAYER, { 80, 10, 100, 65 }, 0, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 15, 35, 160, 10 }, kGroupStart | kTabStop, "%human_label" },
		{ Kind::CheckBox, IDC_HAS_MAX_LEVEL, { 15, 55, 105, 10 }, kGroupStart | kTabStop, "%level_cap_label" },
		{ Kind::Edit, IDC_MAX_LEVEL, { 30, 65, 50, 12 }, kDigits, "" },
		{ Kind::Group, IDC_ALIGNMENT, { 10, 85, 170, 85 }, 0, "%alignment_label" },
		{ Kind::CheckBox, IDC_CUSTOM_ALIGNMENTS, { 20, 100, 145, 10 }, kGroupStart | kTabStop, "%custom_alignments" },
		{ Kind::CheckBox, IDC_ALIGNMENT_LIFE, { 20, 120, 65, 10 }, kTabStop, "Life" },
		{ Kind::CheckBox, IDC_ALIGNMENT_ORDER, { 105, 120, 65, 10 }, kTabStop, "Order" },
		{ Kind::CheckBox, IDC_ALIGNMENT_DEATH, { 20, 135, 65, 10 }, kTabStop, "Death" },
		{ Kind::CheckBox, IDC_ALIGNMENT_CHAOS, { 105, 135, 65, 10 }, kTabStop, "Chaos" },
		{ Kind::CheckBox, IDC_ALIGNMENT_NATURE, { 20, 150, 65, 10 }, kTabStop, "Nature" },
		{ Kind::CheckBox, IDC_ALIGNMENT_MIGHT, { 105, 150, 65, 10 }, kTabStop, "Might" },
		{ Kind::Text, IDC_STATIC, { 10, 175, 90, 10 }, kGroupStart, "%ai_priority_label" },
		{ Kind::Combo, IDC_AI_IMPORTANCE, { 20, 185, 125, 40 }, 0, "" },
	};

	ControlTemplate const map_properties_teams[] = {
		{ Kind::CheckBox, IDC_ENABLE_TEAMS, { 5, 5, 115, 10 }, kGroupStart | kTabStop, "%enable_teams" },
		{ Kind::Group, IDC_STATIC, { 5, 20, 135, 25 }, 0, "%number_teams_label" },
		{ Kind::RadioButton, IDC_TEAM_COUNT_1, { 15, 30, 20, 10 }, kGroupStart, "&1" },
		{ Kind::RadioButton, IDC_TEAM_COUNT_2, { 40, 30, 20, 10 }, 0, "&2" },
		{ Kind::RadioButton, IDC_TEAM_COUNT_3, { 65, 30, 20, 10 }, 0, "&3" },
		{ Kind::RadioButton, IDC_TEAM_COUNT_4, { 90, 30, 20, 10 }, 0, "&4" },
		{ Kind::RadioButton, IDC_TEAM_COUNT_5, { 115, 30, 20, 10 }, 0, "&5" },
		{ Kind::Group, IDC_STATIC, { 5, 50, 165, 120 }, 0, "%team_assignment_label" },
		{ Kind::Text, IDC_STATIC, { 10, 60, 70, 10 }, kGroupStart, "%team_number_label" },
		{ Kind::Text, IDC_STATIC, { 85, 60, 10, 10 }, kGroupStart | kCentered, "1" },
		{ Kind::Text, IDC_STATIC, { 100, 60, 10, 10 }, kGroupStart | kCentered, "2" },
		{ Kind::Text, IDC_STATIC, { 115, 60, 10, 10 }, kGroupStart | kCentered, "3" },
		{ Kind::Text, IDC_STATIC, { 130, 60, 10, 10 }, kGroupStart | kCentered, "4" },
		{ Kind::Text, IDC_STATIC, { 145, 60, 10, 10 }, kGroupStart | kCentered, "5" },
		{ Kind::Text, IDC_PLAYER_1_LABEL, { 10, 75, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_1_TEAM_1, { 85, 75, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_1_TEAM_2, { 100, 75, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_1_TEAM_3, { 115, 75, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_1_TEAM_4, { 130, 75, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_1_TEAM_5, { 145, 75, 8, 10 }, 0, "" },
		{ Kind::Text, IDC_PLAYER_2_LABEL, { 10, 90, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_2_TEAM_1, { 85, 90, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_2_TEAM_2, { 100, 90, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_2_TEAM_3, { 115, 90, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_2_TEAM_4, { 130, 90, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_2_TEAM_5, { 145, 90, 8, 10 }, 0, "" },
		{ Kind::Text, IDC_PLAYER_3_LABEL, { 10, 105, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_3_TEAM_1, { 85, 105, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_3_TEAM_2, { 100, 105, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_3_TEAM_3, { 115, 105, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_3_TEAM_4, { 130, 105, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_3_TEAM_5, { 145, 105, 8, 10 }, 0, "" },
		{ Kind::Text, IDC_PLAYER_4_LABEL, { 10, 120, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_4_TEAM_1, { 85, 120, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_4_TEAM_2, { 100, 120, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_4_TEAM_3, { 115, 120, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_4_TEAM_4, { 130, 120, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_4_TEAM_5, { 145, 120, 8, 10 }, 0, "" },
		{ Kind::Text, IDC_PLAYER_5_LABEL, { 10, 135, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_5_TEAM_1, { 85, 135, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_5_TEAM_2, { 100, 135, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_5_TEAM_3, { 115, 135, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_5_TEAM_4, { 130, 135, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_5_TEAM_5, { 145, 135, 8, 10 }, 0, "" },
		{ Kind::Text, IDC_PLAYER_6_LABEL, { 10, 150, 70, 10 }, kGroupStart | kClickable, "Player label" },
		{ Kind::RadioButton, IDC_PLAYER_6_TEAM_1, { 85, 150, 8, 10 }, kGroupStart, "" },
		{ Kind::RadioButton, IDC_PLAYER_6_TEAM_2, { 100, 150, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_6_TEAM_3, { 115, 150, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_6_TEAM_4, { 130, 150, 8, 10 }, 0, "" },
		{ Kind::RadioButton, IDC_PLAYER_6_TEAM_5, { 145, 150, 8, 10 }, 0, "" },
	};

	ControlTemplate const ownable_scriptable_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 116 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 0, 118, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 56, 118, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 110, 118, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 118, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const map_properties_allowed[] = {
		{ Kind::CheckList, IDC_ALLOWED_LIST, { 10, 15, 220, 170 }, kSorted | kColumns, "" },
		{ Kind::CheckBox, IDC_CUSTOM_ALLOWED, { 5, 5, 180, 10 }, kTabStop, "%custom_label" },
	};

	ControlTemplate const random_dwelling_owner[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 91, 98 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const random_dwelling_linkage[] = {
		{ Kind::Text, IDC_PANE, { 7, 7, 170, 90 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const linked_object_link[] = {
		{ Kind::Group, IDC_STATIC, { 0, 0, 170, 90 }, 0, "%link_title" },
		{ Kind::RadioButton, IDC_LINK_NONE, { 5, 15, 160, 10 }, kGroupStart, "%link_none" },
		{ Kind::RadioButton, IDC_LINK_TOWN, { 5, 30, 160, 10 }, 0, "%link_town" },
		{ Kind::Combo, IDC_LINK_TOWN_NAME, { 20, 40, 145, 80 }, kSorted, "" },
		{ Kind::RadioButton, IDC_LINK_PLAYER, { 5, 60, 160, 10 }, 0, "%link_player" },
		{ Kind::Combo, IDC_LINK_PLAYER_COLOR, { 20, 70, 145, 70 }, 0, "" },
	};

	ControlTemplate const random_monster_properties[] = {
		{ Kind::Text, IDC_PATROL_INFO_PANE, { 7, 7, 216, 67 }, kGroupStart | kFrame, "" },
		{ Kind::Text, IDC_LINK_PANE, { 7, 77, 170, 90 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const garrison_properties[] = {
		{ Kind::CheckBox, IDC_CUSTOM_GARRISON, { 5, 10, 85, 10 }, kTabStop, "%custom_label" },
		{ Kind::Text, IDC_PANE, { 5, 20, 216, 77 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const garrison_events[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%category_label" },
		{ Kind::Combo, IDC_EVENT_CATEGORY, { 7, 17, 216, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 34, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_PANE, { 7, 40, 216, 147 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const garrison_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 200, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 20, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 62, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const garrison_built_in_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 35 }, 0, "" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 0, 37, 50, 14 }, 0, "%edit_button" },
	};

	ControlTemplate const garrison_timed_event_list[] = {
		{ Kind::List, IDC_TIMED_EVENT_LIST, { 0, 0, 216, 131 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 1, 133, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 57, 133, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 111, 133, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 133, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const garrison_named_event_list[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 131 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_BUTTON, { 1, 133, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 57, 133, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 111, 133, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 166, 133, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const patrol_info[] = {
		{ Kind::Group, IDC_STATIC, { 0, 0, 216, 67 }, 0, "%patrol_label" },
		{ Kind::CheckBox, IDC_CUSTOM_PATROL, { 8, 10, 200, 10 }, kTabStop, "%custom_patrol" },
		{ Kind::Text, IDC_PATROL_TYPE_LABEL, { 8, 26, 37, 8 }, kGroupStart | kRightAligned, "%patrol_type" },
		{ Kind::RadioButton, IDC_PATROL_GUARD, { 52, 24, 50, 10 }, kGroupStart, "%guard" },
		{ Kind::RadioButton, IDC_PATROL_WANDER, { 102, 24, 106, 10 }, 0, "%wander" },
		{ Kind::Text, IDC_PATROL_RADIUS_LABEL, { 8, 45, 37, 8 }, kGroupStart | kRightAligned, "%patrol_radius" },
		{ Kind::Slider, IDC_PATROL_RADIUS_SLIDER, { 52, 39, 116, 15 }, kTabStop, "Slider1" },
		{ Kind::Text, IDC_PATROL_RADIUS, { 168, 42, 40, 8 }, kGroupStart, "radius" },
		{ Kind::Text, IDC_PATROL_MIN_RADIUS, { 52, 53, 58, 8 }, kGroupStart, "min radius" },
		{ Kind::Text, IDC_PATROL_MAX_RADIUS, { 110, 53, 58, 8 }, kGroupStart | kRightAligned, "max radius" },
	};

	ControlTemplate const ownable_garrison_properties[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 50, 10 }, kGroupStart, "%owner_label" },
		{ Kind::Combo, IDC_OWNER, { 55, 5, 85, 85 }, 0, "" },
		{ Kind::CheckBox, IDC_CUSTOM_GARRISON, { 5, 30, 85, 10 }, kTabStop, "%custom_label" },
		{ Kind::Text, IDC_PANE, { 5, 40, 216, 77 }, kGroupStart | kFrame, "" },
		{ Kind::CheckBox, IDC_CAN_REMOVE_GARRISON, { 5, 125, 200, 10 }, kTabStop, "%can_remove_label" },
	};

	ControlTemplate const map_properties_winloss[] = {
		{ Kind::CheckBox, IDC_ENABLE_STANDARD_VICTORY, { 7, 7, 225, 10 }, kTabStop, "%enable_standard_victory_checkbox" },
		{ Kind::CheckBox, IDC_VICTORY_CUSTOMIZE, { 7, 19, 225, 10 }, kTabStop, "%victory_customize_checkbox" },
		{ Kind::Edit, IDC_VICTORY_CONDITION, { 13, 29, 219, 75 }, kLines | kEnterIsText, "" },
		{ Kind::Line, IDC_STATIC, { 7, 108, 225, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_LOSS_CUSTOMIZE, { 7, 113, 225, 10 }, kTabStop, "%loss_customize_checkbox" },
		{ Kind::Edit, IDC_LOSS_CONDITION, { 13, 123, 219, 75 }, kLines | kEnterIsText, "" },
	};

	ControlTemplate const new_map[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 143, 40 }, kGroupStart, "%map_size" },
		{ Kind::RadioButton, IDC_NEW_MAP_SMALL, { 15, 17, 60, 10 }, kGroupStart, "%small" },
		{ Kind::RadioButton, IDC_NEW_MAP_MEDIUM, { 15, 30, 60, 10 }, 0, "%medium" },
		{ Kind::RadioButton, IDC_NEW_MAP_LARGE, { 82, 17, 60, 10 }, 0, "%large" },
		{ Kind::RadioButton, IDC_NEW_MAP_EXTRA_LARGE, { 82, 30, 60, 10 }, 0, "%extra_large" },
		{ Kind::CheckBox, IDC_NEW_MAP_TWO_LEVEL, { 7, 50, 143, 10 }, kGroupStart | kTabStop, "%two_level" },
		{ Kind::PushButton, IDOK, { 157, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 157, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const random_monster_strength[] = {
		{ Kind::CheckBox, IDC_CUSTOM_STRENGTH, { 7, 7, 216, 10 }, kTabStop, "%custom" },
		{ Kind::Text, IDC_STATIC, { 7, 24, 80, 8 }, kGroupStart, "%min_strength" },
		{ Kind::Edit, IDC_MINIMUM_STRENGTH, { 94, 21, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_MINIMUM_STRENGTH_SPIN, { 125, 21, 9, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Text, IDC_STATIC, { 141, 24, 82, 8 }, kGroupStart, "%peons" },
		{ Kind::Text, IDC_STATIC, { 7, 40, 80, 8 }, kGroupStart, "%max_strength" },
		{ Kind::Edit, IDC_MAXIMUM_STRENGTH, { 94, 37, 40, 14 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_MAXIMUM_STRENGTH_SPIN, { 125, 37, 9, 14 }, kInsideEdit, "Spin2" },
		{ Kind::Text, IDC_STATIC, { 141, 40, 82, 8 }, kGroupStart, "%peons" },
		{ Kind::Text, IDC_STATIC, { 7, 54, 216, 8 }, kGroupStart, "%peon_description" },
		{ Kind::Line, IDC_STATIC, { 7, 66, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 71, 216, 8 }, kGroupStart, "%configurations" },
		{ Kind::Edit, IDC_STRENGTH_CONFIGURATIONS, { 7, 81, 216, 108 }, kLines | kReadOnly, "" },
	};

	ControlTemplate const map_properties_cut_scene[] = {
		{ Kind::CheckBox, IDC_ENABLE_CUT_SCENE, { 7, 7, 225, 10 }, kTabStop, "%enable" },
		{ Kind::Group, IDC_STATIC, { 7, 21, 225, 92 }, 0, "%image" },
		{ Kind::List, IDC_CUT_SCENE_IMAGE_LIST, { 14, 31, 102, 75 }, kSorted, "" },
		{ Kind::Picture, IDC_CUT_SCENE_IMAGE, { 123, 31, 102, 75 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 119, 50, 8 }, kGroupStart, "%voice_over" },
		{ Kind::Combo, IDC_CUT_SCENE_VOICE_OVER, { 64, 117, 168, 96 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 7, 133, 225, 8 }, kGroupStart, "%message" },
		{ Kind::Edit, IDC_CUT_SCENE_MESSAGE, { 7, 143, 225, 46 }, kLines, "" },
	};

	ControlTemplate const carryover_hero_properties[] = {
		{ Kind::Text, IDC_STATIC, { 7, 9, 55, 8 }, kGroupStart, "%owner" },
		{ Kind::Combo, IDC_OWNER, { 69, 7, 154, 100 }, 0, "" },
		{ Kind::Group, IDC_STATIC, { 7, 23, 216, 52 }, 0, "%identity" },
		{ Kind::RadioButton, IDC_ANY_HERO, { 14, 33, 202, 10 }, kGroupStart, "%any_hero" },
		{ Kind::RadioButton, IDC_SPECIFIC_HERO, { 14, 45, 202, 10 }, 0, "%specific_hero" },
		{ Kind::Combo, IDC_HERO_NAME, { 25, 55, 191, 96 }, kGroupStart | kTyped | kSorted, "" },
		{ Kind::Text, IDC_PATROL_INFO_PANE, { 7, 79, 216, 67 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const map_properties_carryover_artifacts[] = {
		{ Kind::Group, IDC_STATIC, { 7, 7, 225, 90 }, 0, "%previous" },
		{ Kind::Group, IDC_STATIC, { 7, 99, 225, 91 }, 0, "%subsequent" },
		{ Kind::CheckList, IDC_CARRYOVER_IN_ARTIFACTS, { 14, 18, 211, 72 }, kSorted | kColumns, "" },
		{ Kind::CheckList, IDC_CARRYOVER_OUT_ARTIFACTS, { 14, 111, 211, 72 }, kSorted | kColumns, "" },
	};

	ControlTemplate const ai_data_property_page[] = {
		{ Kind::Text, IDC_STATIC, { 10, 5, 85, 10 }, kGroupStart, "%ai_importance_label" },
		{ Kind::Combo, IDC_AI_IMPORTANCE, { 15, 15, 135, 60 }, 0, "" },
	};

	ControlTemplate const map_properties_artifact_ai_importance[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 220, 8 }, kGroupStart, "%label" },
		{ Kind::List, IDC_AI_IMPORTANCE_LIST, { 10, 15, 220, 150 }, kSorted, "" },
		{ Kind::PushButton, IDC_ADD_AI_IMPORTANCE, { 15, 170, 50, 15 }, 0, "%add_button" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 95, 170, 50, 15 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 175, 170, 50, 15 }, 0, "%remove_button" },
	};

	ControlTemplate const artifact_ai_importance[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 115, 8 }, kGroupStart, "%artifacts_label" },
		{ Kind::List, IDC_ARTIFACT_LIST, { 7, 17, 115, 101 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 10, 125, 125, 10 }, kGroupStart, "%importance_label" },
		{ Kind::Combo, IDC_AI_IMPORTANCE, { 15, 135, 120, 35 }, 0, "" },
		{ Kind::PushButton, IDOK, { 129, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 129, 24, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const campaign_properties_name[] = {
		{ Kind::Text, IDC_STATIC, { 7, 7, 216, 8 }, kGroupStart, "%name" },
		{ Kind::Edit, IDC_NAME, { 7, 17, 283, 14 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 7, 35, 216, 8 }, kGroupStart, "%description" },
		{ Kind::Edit, IDC_CAMPAIGN_DESCRIPTION, { 7, 45, 283, 145 }, kLines | kEnterIsText, "" },
	};

	ControlTemplate const enter_string[] = {
		{ Kind::Text, IDC_ENTER_STRING_PROMPT, { 5, 5, 180, 20 }, kGroupStart, "" },
		{ Kind::Edit, IDC_ENTER_STRING_TEXT, { 5, 25, 180, 15 }, 0, "" },
		{ Kind::PushButton, IDOK, { 38, 50, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 104, 50, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const obstacle_tool[] = {
		{ Kind::Text, IDC_TERRAIN_TYPE_LABEL, { 0, 0, 100, 8 }, kGroupStart, "%obstacle_brush_label" },
		{ Kind::Combo, IDC_OBSTACLE_BRUSH, { 0, 10, 100, 300 }, 0, "" },
		{ Kind::PushButton, IDC_FILL_OBSTACLE_AREA, { 5, 25, 15, 15 }, 0, "" },
		{ Kind::PushButton, IDC_OBSTACLE_BRUSH_INFO, { 35, 25, 15, 15 }, 0, "" },
		{ Kind::PushButton, IDC_PAINT_OBSTACLE_AREA, { 65, 25, 15, 15 }, 0, "" },
		{ Kind::PushButton, IDC_ERASE_OBSTACLE_AREA, { 80, 25, 15, 15 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 45, 95, 10 }, kGroupStart, "%brush_size_label" },
		{ Kind::Combo, IDC_OBSTACLE_BRUSH_SIZE, { 0, 55, 100, 55 }, 0, "" },
	};

	ControlTemplate const obstacle_brush_customize_page[] = {
		{ Kind::PushButton, IDC_CHANGE_OBSTACLE_BRUSH, { 170, 25, 80, 15 }, 0, "%change_button" },
		{ Kind::PushButton, IDC_ADD_OBSTACLE_BRUSH, { 170, 40, 80, 15 }, 0, "%add_button" },
		{ Kind::PushButton, IDC_COPY_OBSTACLE_BRUSH, { 170, 55, 80, 15 }, 0, "%copy_button" },
		{ Kind::PushButton, IDC_DELETE_OBSTACLE_BRUSH, { 170, 70, 80, 15 }, 0, "%delete_button" },
		{ Kind::PushButton, IDC_RESET_OBSTACLE_BRUSHES, { 7, 7, 50, 14 }, 0, "%reset_button" },
		{ Kind::List, IDC_OBSTACLE_BRUSHES, { 7, 27, 153, 147 }, 0, "" },
		{ Kind::PushButton, IDC_EXPORT_OBSTACLE_BRUSH, { 170, 95, 80, 15 }, 0, "%export_brush" },
		{ Kind::PushButton, IDC_IMPORT_OBSTACLE_BRUSH, { 170, 110, 80, 15 }, 0, "%import_brush" },
		{ Kind::PushButton, IDC_EXPORT_OBSTACLE_BRUSH_TEXT, { 170, 135, 80, 15 }, 0, "%export_brush_text" },
		{ Kind::PushButton, IDC_IMPORT_OBSTACLE_BRUSH_TEXT, { 170, 150, 80, 15 }, 0, "%import_brush_text" },
	};

	ControlTemplate const obstacle_brush_properties[] = {
		{ Kind::Text, IDC_STATIC, { 0, 5, 125, 15 }, kGroupStart | kRightAligned, "%name" },
		{ Kind::Edit, IDC_OBSTACLE_BRUSH_NAME, { 130, 5, 280, 15 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 25, 125, 15 }, kGroupStart | kRightAligned, "%description" },
		{ Kind::Edit, IDC_OBSTACLE_BRUSH_DESCRIPTION, { 130, 25, 280, 30 }, kLines | kEnterIsText, "" },
		{ Kind::Combo, IDC_OBSTACLE_BRUSH_LAYERS, { 5, 65, 75, 85 }, 0, "" },
		{ Kind::PushButton, IDC_ADD_LAYER, { 85, 65, 55, 15 }, 0, "%add_layer" },
		{ Kind::PushButton, IDC_DELETE_LAYER, { 145, 65, 55, 15 }, 0, "%delete_layer" },
		{ Kind::PushButton, IDC_MOVE_LAYER, { 205, 65, 55, 15 }, 0, "%move_layer" },
		{ Kind::Text, IDC_STATIC, { 0, 80, 110, 15 }, kGroupStart | kRightAligned | kOneLine, "%fill_factor" },
		{ Kind::Edit, IDC_LAYER_FILL_FACTOR, { 115, 80, 45, 15 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_LAYER_FILL_FACTOR_SPIN, { 130, 80, 11, 15 }, kInsideEdit, "Spin2" },
		{ Kind::Text, IDC_STATIC, { 0, 95, 110, 15 }, kGroupStart | kRightAligned | kOneLine, "%layer_width" },
		{ Kind::Edit, IDC_LAYER_WIDTH, { 115, 95, 45, 15 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_LAYER_WIDTH_SPIN, { 150, 95, 11, 14 }, kInsideEdit, "Spin1" },
		{ Kind::CheckBox, IDC_EXTEND_PAST_OUTER, { 0, 110, 110, 15 }, kTabStop, "%extend_past_outer" },
		{ Kind::Edit, IDC_OUTER_EXTENSION, { 115, 110, 45, 15 }, kDigits | kRightAligned, "" },
		{ Kind::Spin, IDC_OUTER_EXTENSION_SPIN, { 150, 110, 11, 14 }, kInsideEdit, "Spin3" },
		{ Kind::Text, IDC_STATIC, { 165, 110, 95, 15 }, kGroupStart | kOneLine, "%extend_outer_amount" },
		{ Kind::Group, IDC_LAYER_PANE, { 0, 130, 260, 180 }, kHidden, "Layer entries go here" },
		{ Kind::Group, IDC_PALETTES_PANE, { 270, 65, 260, 245 }, kHidden, "Palettes go here" },
		{ Kind::PushButton, IDOK, { 208, 320, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 274, 320, 50, 14 }, 0, "%cancel_button" },
	};

	ControlTemplate const unused_420[] = {
		{ Kind::PushButton, 1440, { 156, 7, 50, 14 }, kDefault, "%find_next" },
		{ Kind::PushButton, 1441, { 156, 26, 50, 14 }, 0, "%find_prev" },
		{ Kind::Combo, IDC_FIND_OBJECT_TYPE, { 7, 7, 142, 264 }, kSorted, "" },
	};

	ControlTemplate const unused_421[] = {
		{ Kind::List, IDC_EVENT_LIST, { 0, 0, 216, 27 }, 0, "" },
		{ Kind::PushButton, IDC_EDIT_BUTTON, { 0, 29, 50, 14 }, 0, "%edit_button" },
	};

	ControlTemplate const random_conservatory_properties[] = {
		{ Kind::Text, IDC_CONSERVATORY_LINK_PANE, { 7, 225, 170, 90 }, kGroupStart | kFrame, "" },
		{ Kind::PushButton, IDOK, { 259, 7, 50, 14 }, kGroupStart | kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 259, 24, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Text, IDC_CONSERVATORY_SPELLS_PANE, { 7, 7, 246, 214 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const conservatory_properties[] = {
		{ Kind::PushButton, IDOK, { 260, 7, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 260, 24, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Text, IDC_CONSERVATORY_SPELLS_PANE, { 7, 7, 246, 214 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const unused_424[] = {
		{ Kind::CheckBox, IDC_CUSTOM_GARRISON, { 5, 10, 85, 10 }, kTabStop, "%custom_label" },
		{ Kind::Text, IDC_PANE, { 5, 20, 216, 77 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const unused_425[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 8 }, kGroupStart, "%target" },
		{ Kind::Combo, IDC_SCRIPT_TARGET, { 0, 10, 216, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 0, 26, 216, 8 }, kGroupStart, "%amount" },
		{ Kind::Edit, IDC_SCRIPT_ADJUSTMENT, { 0, 36, 40, 14 }, kDigits, "" },
		{ Kind::Spin, IDC_SCRIPT_ADJUSTMENT_SPIN, { 30, 36, 10, 14 }, kInsideEdit, "Spin1" },
	};

	ControlTemplate const conservatory_spells[] = {
		{ Kind::Combo, IDC_SPELL_ALIGNMENT, { 7, 7, 100, 96 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 114, 9, 45, 8 }, kGroupStart | kRightAligned, "%spell_level_label" },
		{ Kind::Combo, IDC_SPELL_LEVEL, { 166, 7, 25, 96 }, 0, "" },
		{ Kind::Line, IDC_STATIC, { 7, 23, 216, 1 }, kGroupStart, "" },
		{ Kind::Line, IDC_STATIC, { 114, 28, 1, 159 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 28, 100, 8 }, kGroupStart, "%required_spells_label" },
		{ Kind::CheckList, IDC_REQUIRED_SPELLS, { 7, 38, 100, 149 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 122, 28, 101, 8 }, kGroupStart, "%potential_spells_label" },
		{ Kind::CheckList, IDC_POTENTIAL_SPELLS, { 122, 38, 101, 149 }, kSorted, "" },
	};

	ControlTemplate const campaign_properties_carryover[] = {
		{ Kind::CheckBox, IDC_CARRYOUT, { 10, 10, 280, 10 }, kTabStop, "%carryout" },
		{ Kind::CheckBox, IDC_CARRYIN, { 10, 30, 280, 10 }, kTabStop, "%carryin" },
		{ Kind::Text, IDC_CARRYIN_LABEL, { 15, 39, 275, 10 }, kGroupStart, "%carryin_data_name_label" },
		{ Kind::List, IDC_CARRYIN_CAMPAIGNS, { 15, 50, 275, 115 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_CARRYIN, { 70, 175, 50, 14 }, 0, "%new_button" },
		{ Kind::PushButton, IDC_EDIT_CARRYIN, { 125, 175, 50, 14 }, 0, "%edit_button" },
		{ Kind::PushButton, IDC_REMOVE_CARRYIN, { 180, 175, 50, 14 }, 0, "%remove_button" },
	};

	ControlTemplate const campaign_properties_choose_position[] = {
		{ Kind::CheckBox, IDC_ENABLE_POSITION_CHOICE, { 5, 5, 295, 15 }, kTabStop, "%choose_position_enable" },
		{ Kind::Text, IDC_CHOICE_TEXT_LABEL, { 25, 20, 255, 10 }, kGroupStart, "%choose_position_text_label" },
		{ Kind::Edit, IDC_CHOICE_TEXT, { 45, 30, 250, 25 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_MAX_HUMAN_POSITIONS_LABEL, { 25, 60, 130, 10 }, kGroupStart, "%max_human_positions_label" },
		{ Kind::Edit, IDC_MAX_HUMAN_POSITIONS, { 160, 60, 35, 15 }, kDigits, "" },
		{ Kind::Spin, IDC_MAX_HUMAN_POSITIONS_SPIN, { 185, 60, 11, 14 }, kInsideEdit, "Spin1" },
		{ Kind::Group, IDC_STATIC, { 25, 75, 275, 130 }, 0, "" },
		{ Kind::Text, IDC_CHOICE_PLAYER_LABEL, { 35, 85, 70, 15 }, kGroupStart, "%player_label" },
		{ Kind::Combo, IDC_CHOICE_PLAYER, { 105, 85, 100, 65 }, 0, "" },
		{ Kind::CheckBox, IDC_HUMAN_CHECKBOX, { 35, 105, 160, 10 }, kGroupStart | kTabStop, "%human_label" },
		{ Kind::Text, IDC_CHOICE_PORTRAIT_LABEL, { 50, 120, 205, 10 }, kGroupStart, "%select_portrait_from" },
		{ Kind::Combo, IDC_HERO_CLASS, { 55, 135, 100, 120 }, 0, "" },
		{ Kind::Combo, IDC_GENDER, { 170, 135, 100, 50 }, 0, "" },
		{ Kind::Picture, IDC_PORTRAIT, { 45, 160, 38, 35 }, kGroupStart | kFrame, "" },
		{ Kind::Spin, IDC_PORTRAIT_SPIN, { 83, 160, 11, 35 }, 0, "Spin1" },
		{ Kind::CheckBox, IDC_CUSTOMIZE_HELP_STRINGS, { 105, 155, 175, 10 }, kTabStop, "%customize_help_strings" },
		{ Kind::Text, IDC_STATIC, { 110, 165, 65, 15 }, kGroupStart, "%balloon_help" },
		{ Kind::Edit, IDC_BALLOON_HELP, { 175, 165, 115, 15 }, 0, "" },
		{ Kind::Text, IDC_STATIC, { 110, 180, 65, 15 }, kGroupStart, "%right_click_text" },
		{ Kind::Edit, IDC_RIGHT_CLICK_TEXT, { 175, 180, 115, 15 }, 0, "" },
	};

	DialogTemplate const templates[] = {
		{ IDD_ABOUTBOX, "about_box", 235, 55, 0, "%title", aboutbox },
		{ IDD_NEW_CAMPAIGN, "new_campaign", 214, 111, 0, "%title", new_campaign },
		{ IDD_OBJECT_PALETTES, "object_palettes", 251, 181, 0, "%title", object_palettes },
		{ IDD_EDIT_OBJECT_PALETTE, "edit_object_palette", 252, 226, 0, "%title", edit_object_palette },
		{ IDD_TERRAIN_TOOL, "terrain_tool", 100, 87, kHidden | kInside, "", terrain_tool },
		{ IDD_ELEVATION_TOOL, "elevation_tool", 100, 87, kHidden | kInside, "", elevation_tool },
		{ IDD_SHRINE_PROPERTIES, "shrine_properties", 186, 138, 0, "%title", shrine_properties },
		{ IDD_OWNABLE_PROPERTIES, "ownable_properties", 162, 111, 0, "%title", ownable_properties },
		{ IDD_TOWN_PROPERTIES, "town_properties_general", 230, 202, 0, "%title", town_properties },
		{ IDD_SELECT_SPELL, "select_spell", 186, 125, 0, "%title", select_spell },
		{ IDD_CREATE_ARTIFACT, "create_artifact", 186, 147, 0, "%title", create_artifact },
		{ IDD_CREATURE_STACK_PROPERTIES, "creature_stack_properties", 247, 143, 0, "%title", creature_stack_properties },
		{ IDD_ARTIFACT_BACKPACK, "artifact_backpack", 160, 78, kInside, "", artifact_backpack },
		{ IDD_ARMY_TROOPS, "army_troops", 216, 77, kInside, "", army_troops },
		{ IDD_HERO_PROPERTIES, "hero_properties_general", 230, 198, 0, "%title", hero_properties },
		{ IDD_HERO_ARTIFACTS, "hero_properties_artifacts", 230, 210, 0, "%title", hero_artifacts },
		{ IDD_HERO_BACKPACK, "artifact_backpack", 200, 78, kInside, "", hero_backpack },
		{ IDD_HERO_SKILLS, "hero_properties_skills", 230, 210, 0, "%title", hero_skills },
		{ IDD_SELECT_SKILL, "select_skill", 221, 122, 0, "%title", select_skill },
		{ IDD_HERO_SPELLS, "hero_properties_spells", 230, 210, 0, "%title", hero_spells },
		{ IDD_HERO_BONUSES, "hero_properties_bonuses", 230, 82, 0, "%title", hero_bonuses },
		{ IDD_ARMY_PROPERTIES, "army_properties_general", 230, 212, 0, "%title", army_properties },
		{ IDD_TOWN_BUILDINGS, "town_properties_buildings", 230, 194, 0, "%title", town_buildings },
		{ IDD_TOWN_SPELLS, "town_properties_spells", 230, 194, 0, "%title", town_spells },
		{ IDD_CREATE_BOOLEAN_EXPRESSION, "create_script_boolean_expression", 230, 162, 0, "%title", create_boolean_expression },
		{ IDD_BINARY_EXPRESSION, "binary_expression", 216, 94, kInside, "", binary_expression },
		{ IDD_UNARY_EXPRESSION, "", 216, 94, kInside, "", unary_expression },
		{ IDD_SIMPLE_EXPRESSION, "", 216, 94, kInside, "", {} },
		{ IDD_SCRIPT_VARIABLE, "script_variable", 216, 94, kInside, "", script_variable },
		{ IDD_NUMERIC_LITERAL, "script_numeric_literal", 216, 94, kInside, "", numeric_literal },
		{ IDD_CREATE_SCRIPT_ACTION, "create_script_action", 230, 217, 0, "%title", create_script_action },
		{ IDD_SCRIPT_CONDITIONAL, "script_conditional", 216, 154, kInside, "", script_conditional },
		{ IDD_SCRIPT_SIMPLE, "", 216, 154, kInside, "", {} },
		{ IDD_SCRIPT_SIMPLE_PLAYER_ACTION, "script_simple_player_action", 216, 154, kInside, "", script_simple_player_action },
		{ IDD_SCRIPT_QUESTION, "script_question", 216, 154, kInside, "", script_question },
		{ IDD_SCRIPT_SET_VARIABLE, "script_set_variable", 216, 154, kInside, "", script_set_variable },
		{ IDD_SCRIPT_SET_CONDITION_TEXT, "script_set_condition_text", 216, 154, kInside, "", script_set_condition_text },
		{ IDD_SCRIPT_SEQUENCE, "script_sequence", 216, 154, kInside, "", script_sequence },
		{ IDD_HERO_EVENTS, "properties_events", 230, 210, 0, "%title", hero_events },
		{ IDD_HERO_TIMED_EVENT_LIST, "event_list", 216, 164, kInside, "", hero_timed_event_list },
		{ IDD_TOWN_EVENTS, "properties_events", 230, 194, 0, "%title", town_events },
		{ IDD_TOWN_TIMED_EVENT_LIST, "event_list", 216, 147, kInside, "", town_timed_event_list },
		{ IDD_SCRIPT_DISPLAY_TEXT, "script_display_text", 216, 154, kInside, "", script_display_text },
		{ IDD_SCRIPT_ARTIFACT_ACTION, "artifact_action", 216, 154, kInside, "", script_artifact_action },
		{ IDD_SCRIPT_ARTIFACT_LIST, "artifact_backpack", 216, 117, kInside, "", script_artifact_list },
		{ IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE, "adjust_hero_attribute", 216, 154, kInside, "", script_adjust_hero_attribute },
		{ IDD_SCRIPT_ADJUST_LUCK_OR_MORALE, "adjust_luck_or_morale", 216, 154, kInside, "", script_adjust_luck_or_morale },
		{ IDD_SCRIPT_MATERIAL_ACTION, "script_material_action", 216, 154, kInside, "", script_material_action },
		{ IDD_SCRIPT_GIVE_SPELL, "script_give_spell", 216, 154, kInside, "", script_give_spell },
		{ IDD_SCRIPT_INCREASE_CUR_MOVEMENT, "script_increase_cur_movement", 216, 154, kInside, "", script_increase_cur_movement },
		{ IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS, "adjust_cur_spell_points", 216, 154, kInside, "", script_adjust_cur_spell_points },
		{ IDD_SCRIPT_INCREASE_EXPERIENCE, "script_increase_experience", 216, 154, kInside, "", script_increase_experience },
		{ IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL, "script_increase_experience_level", 216, 154, kInside, "", script_increase_experience_level },
		{ IDD_SCRIPT_CHANGE_OWNER, "script_change_owner", 216, 154, kInside, "", script_change_owner },
		{ IDD_SCRIPT_INCREASE_SKILL, "script_increase_skill", 216, 154, kInside, "", script_increase_skill },
		{ IDD_SCRIPT_GIVE_SKILL, "script_give_skill", 216, 154, kInside, "", script_give_skill },
		{ IDD_SCRIPT_CREATURE_ACTION, "script_creature_action", 216, 154, kInside, "", script_creature_action },
		{ IDD_MAP_PROPERTIES_EVENTS, "map_properties_events", 230, 170, 0, "%title", map_properties_events },
		{ IDD_TIMED_EVENT_LIST, "event_list", 216, 123, kInside, "", timed_event_list },
		{ IDD_GATEWAY_PROPERTIES, "gateway_properties", 186, 68, 0, "%title", gateway_properties },
		{ IDD_DELETION_MARKER_PROPERTIES, "deletion_marker_properties", 186, 55, 0, "%title", deletion_marker_properties },
		{ IDD_SCRIPT_DELETE_ADV_OBJECTS, "script_delete_adv_objects", 216, 154, kInside, "", script_delete_adv_objects },
		{ IDD_RANDOM_NUMBER, "script_random_number", 216, 94, kInside, "", random_number },
		{ IDD_HERO_NAMED_EVENT_LIST, "event_list", 216, 164, kInside, "", hero_named_event_list },
		{ IDD_TOWN_NAMED_EVENT_LIST, "event_list", 216, 147, kInside, "", town_named_event_list },
		{ IDD_SCRIPT_TRIGGER_EVENT, "script_trigger_event", 216, 154, kInside, "", script_trigger_event },
		{ IDD_NAMED_EVENT_LIST, "event_list", 216, 123, kInside, "", named_event_list },
		{ IDD_CAN_GIVE_SKILL, "script_can_give_skill", 217, 100, kInside, "", can_give_skill },
		{ IDD_SIMPLE_TARGETED_EXPRESSION, "script_simple_targeted_expression", 216, 100, kInside, "", simple_targeted_expression },
		{ IDD_TARGETED_ALIGNMENT_EXPRESSION, "script_targeted_alignment_boolean_expression", 216, 100, kInside, "", targeted_alignment_expression },
		{ IDD_SCRIPT_PLAYER_IS_COLOR, "script_player_is_color", 216, 100, kInside, "", script_player_is_color },
		{ IDD_TARGETED_HERO_EXPRESSION, "script_targeted_specific_hero_boolean_expression", 216, 100, kInside, "", targeted_hero_expression },
		{ IDD_PLAYER_OWNS_TOWN, "script_player_owns_town", 216, 100, kInside, "", player_owns_town },
		{ IDD_CREATURES_IN_ARMY, "script_creatures_in_army", 216, 100, kInside, "", creatures_in_army },
		{ IDD_HERO_SKILL_MASTERY, "script_hero_skill_mastery", 216, 100, kInside, "", hero_skill_mastery },
		{ IDD_MATERIAL_QUANTITY, "script_material_quantity", 216, 100, kInside, "", material_quantity },
		{ IDD_SPECIFIC_HERO_EXPRESSION, "script_specific_hero_boolean_expression", 216, 100, kInside, "", specific_hero_expression },
		{ IDD_HAS_ARTIFACT, "script_has_artifact", 216, 100, kInside, "", has_artifact },
		{ IDD_SCRIPT_ADJUST_POPULATION, "adjust_population", 216, 154, kInside, "", script_adjust_population },
		{ IDD_SCRIPT_BUILD_BUILDING, "script_build_building", 216, 154, kInside, "", script_build_building },
		{ IDD_SCRIPT_COMBAT, "script_combat", 216, 154, kInside, "", script_combat },
		{ IDD_SCRIPT_COMBAT_TARGET, "", 202, 140, kInside, "", script_combat_target },
		{ IDD_SCRIPT_COMBAT_TROOPS, "", 202, 141, kInside, "", script_combat_troops },
		{ IDD_SCRIPT_COMBAT_SUBACTIONS, "script_combat_subactions", 202, 140, kInside, "", script_combat_subactions },
		{ IDD_SCRIPT_ACTION_PANE, "script_action_pane", 216, 185, kInside, "", script_action_pane },
		{ IDD_EVENT_SCRIPT, "script_event_properties_script", 230, 199, 0, "%title", event_script },
		{ IDD_TOWN_BUILT_IN_EVENT_LIST, "built_in_event_list", 216, 51, kInside, "", town_built_in_event_list },
		{ IDD_HERO_BUILT_IN_EVENT_LIST, "built_in_event_list", 216, 43, kInside, "", hero_built_in_event_list },
		{ IDD_OWNABLE_TIMED_EVENT, "ownable_timed_event_properties_general", 230, 199, 0, "%title", ownable_timed_event },
		{ IDD_OWNABLE_TRIGGERABLE_EVENT, "ownable_triggerable_event_properties_general", 230, 199, 0, "%title", ownable_triggerable_event },
		{ IDD_OWNABLE_BUILT_IN_EVENT, "ownable_built_in_event_properties_general", 230, 199, 0, "%title", ownable_built_in_event },
		{ IDD_OWNABLE_CONTINUOUS_EVENT, "ownable_continuous_event_properties_general", 230, 199, 0, "%title", ownable_continuous_event },
		{ IDD_GLOBAL_CUSTOM_EVENT, "global_custom_event_properties_general", 230, 199, 0, "%title", global_custom_event },
		{ IDD_GLOBAL_TIMED_EVENT, "global_timed_event_properties_general", 230, 199, 0, "%title", global_timed_event },
		{ IDD_SIGN_PROPERTIES, "sign_properties", 245, 252, 0, "%title", sign_properties },
		{ IDD_EVENT_EFFECTS, "discrete_event_properties_effects", 229, 199, 0, "%title", event_effects },
		{ IDD_SCHOOL_PROPERTIES, "", 214, 217, 0, "%title", school_properties },
		{ IDD_PLACED_EVENT_TRIGGER_PROPERTIES, "placed_event_trigger_properties", 186, 54, 0, "%title", placed_event_trigger_properties },
		{ IDD_RANDOM_SHRINE_PROPERTIES, "shrine_properties", 186, 231, 0, "%title", random_shrine_properties },
		{ IDD_LINKED_OBJECT_PROPERTIES, "linked_object_properties", 184, 127, 0, "%title", linked_object_properties },
		{ IDD_RANDOM_ALTAR_PROPERTIES, "altar_properties", 184, 234, 0, "%title", random_altar_properties },
		{ IDD_GLOBAL_PLACED_EVENT, "global_placed_event_properties_general", 230, 199, 0, "%title", global_placed_event },
		{ IDD_OBELISK_MARKER_PROPERTIES, "obelisk_marker_properties", 164, 62, 0, "%title", obelisk_marker_properties },
		{ IDD_BOOLEAN_EXPRESSION_PANE, "script_boolean_expression_pane", 216, 131, kInside, "", boolean_expression_pane },
		{ IDD_NUMERIC_EXPRESSION_PANE, "script_numeric_expression_pane", 216, 131, kInside, "", numeric_expression_pane },
		{ IDD_CREATE_NUMERIC_EXPRESSION, "create_script_numeric_expression", 230, 162, 0, "%title", create_numeric_expression },
		{ IDD_QUEST_SITE_PROPERTIES, "quest_site_properties_general", 230, 199, 0, "%title", quest_site_properties },
		{ IDD_QUEST_SITE_MESSAGE, "", 230, 199, 0, "%title", quest_site_message },
		{ IDD_QUEST_SITE_CONDITION, "completion_condition_page", 230, 199, 0, "%title", quest_site_condition },
		{ IDD_QUEST_SITE_SCRIPT, "", 230, 199, 0, "%title", quest_site_script },
		{ IDD_MAP_PROPERTIES_OBELISKS, "map_properties_obelisks", 239, 197, 0, "%title", map_properties_obelisks },
		{ IDD_OBELISK_MATERIAL_REWARD, "obelisk_material_reward_properties", 187, 82, 0, "%title", obelisk_material_reward },
		{ IDD_BAD_TYPE, "bad_type_dialog", 249, 152, 0, "%title", bad_type },
		{ IDD_COMBAT_TROOPS, "army_troops", 200, 77, kInside, "", combat_troops },
		{ IDD_TOWN_TROOPS, "army_troops", 200, 77, kInside, "", town_troops },
		{ IDD_ARMY_EVENTS, "properties_events", 230, 196, 0, "%title", army_events },
		{ IDD_ARMY_BUILT_IN_EVENT_LIST, "built_in_event_list", 216, 43, kInside, "", army_built_in_event_list },
		{ IDD_ARMY_NAMED_EVENT_LIST, "event_list", 216, 150, kInside, "", army_named_event_list },
		{ IDD_ARMY_TIMED_EVENT_LIST, "event_list", 216, 150, kInside, "", army_timed_event_list },
		{ IDD_TOWN_SKILLS, "town_properties_skills_random", 230, 202, 0, "%title", town_skills },
		{ IDD_MAP_PROPERTIES_GENERAL, "map_properties_general", 239, 206, 0, "%title", map_properties_general },
		{ IDD_OWNABLE_OWNER, "ownable_owner", 91, 98, kInside, "", ownable_owner },
		{ IDD_OWNABLE_SCRIPTABLE_GENERAL, "ownable_scriptable_properties_general", 230, 146, 0, "%title", ownable_scriptable_general },
		{ IDD_OWNABLE_SCRIPTABLE_EVENTS, "ownable_scriptable_properties_events", 230, 146, 0, "%title", ownable_scriptable_events },
		{ IDD_MAP_PROPERTIES_PLAYER, "map_properties_player", 199, 207, 0, "%title", map_properties_player },
		{ IDD_MAP_PROPERTIES_TEAMS, "map_properties_teams", 179, 177, 0, "%title", map_properties_teams },
		{ IDD_OWNABLE_SCRIPTABLE_EVENT_LIST, "event_list", 216, 132, kInside, "", ownable_scriptable_event_list },
		{ IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_heroes", 239, 197, 0, "%title", map_properties_allowed },
		{ IDD_RANDOM_DWELLING_OWNER, "random_dwelling_properties_owner", 109, 122, 0, "%title", random_dwelling_owner },
		{ IDD_RANDOM_DWELLING_LINKAGE, "random_dwelling_properties_linkage", 184, 103, 0, "%title", random_dwelling_linkage },
		{ IDD_LINKED_OBJECT_LINK, "linked_object_link", 170, 90, kInside, "", linked_object_link },
		{ IDD_RANDOM_MONSTER_PROPERTIES, "random_monster_properties_general", 230, 174, 0, "%title", random_monster_properties },
		{ IDD_GARRISON_PROPERTIES, "garrisoned_properties_garrison", 230, 107, 0, "%title", garrison_properties },
		{ IDD_GARRISON_EVENTS, "properties_events", 230, 194, 0, "%title", garrison_events },
		{ IDD_GARRISON_TROOPS, "army_troops", 200, 77, kInside, "", garrison_troops },
		{ IDD_GARRISON_BUILT_IN_EVENT_LIST, "built_in_event_list", 216, 51, kInside, "", garrison_built_in_event_list },
		{ IDD_GARRISON_TIMED_EVENT_LIST, "event_list", 216, 147, kInside, "", garrison_timed_event_list },
		{ IDD_GARRISON_NAMED_EVENT_LIST, "event_list", 216, 147, kInside, "", garrison_named_event_list },
		{ IDD_PATROL_INFO, "patrol_info_pane", 216, 67, kInside, "", patrol_info },
		{ IDD_OWNABLE_GARRISON_PROPERTIES, "ownable_garrisoned_properties_general", 230, 147, 0, "%title", ownable_garrison_properties },
		{ IDD_MAP_PROPERTIES_WINLOSS, "map_properties_winloss", 239, 206, 0, "%title", map_properties_winloss },
		{ IDD_NEW_MAP, "new_map", 214, 68, 0, "%title", new_map },
		{ IDD_RANDOM_MONSTER_STRENGTH, "strength_page_base", 230, 196, 0, "%title", random_monster_strength },
		{ IDD_MAP_PROPERTIES_CUT_SCENE, "map_properties_cut_scene", 239, 197, 0, "Prologue", map_properties_cut_scene },
		{ IDD_CARRYOVER_HERO_PROPERTIES, "carryover_hero_properties_general", 230, 153, 0, "%title", carryover_hero_properties },
		{ IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS, "carryover_artifacts_page", 239, 197, 0, "%title", map_properties_carryover_artifacts },
		{ IDD_AI_DATA_PROPERTY_PAGE, "properties_ai_importance", 169, 52, 0, "%title", ai_data_property_page },
		{ IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE, "map_properties_artifact_ai_importance", 234, 197, 0, "%title", map_properties_artifact_ai_importance },
		{ IDD_ARTIFACT_AI_IMPORTANCE, "artifact_ai_importance", 186, 157, 0, "%title", artifact_ai_importance },
		{ IDD_CAMPAIGN_PROPERTIES_NAME, "campaign_properties_name", 307, 201, 0, "%title", campaign_properties_name },
		{ IDD_ENTER_STRING, "enter_string", 192, 71, 0, "", enter_string },
		{ IDD_OBSTACLE_TOOL, "obstacle_tool", 100, 71, kHidden | kInside, "", obstacle_tool },
		{ IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE, "obstacle_brush_customize_page", 251, 181, 0, "%title", obstacle_brush_customize_page },
		{ IDD_OBSTACLE_BRUSH_PROPERTIES, "obstacle_brush_properties_dialog", 532, 341, 0, "%title", obstacle_brush_properties },
		{ 420, "", 215, 47, 0, "%find_dialog_caption", unused_420 },
		{ 421, "", 216, 43, kInside, "", unused_421 },
		{ IDD_RANDOM_CONSERVATORY_PROPERTIES, "conservatory_properties", 316, 322, 0, "%title", random_conservatory_properties },
		{ IDD_CONSERVATORY_PROPERTIES, "conservatory_properties", 317, 228, 0, "%title", conservatory_properties },
		{ 424, "", 230, 107, 0, "%title", unused_424 },
		{ 425, "", 216, 154, kInside, "", unused_425 },
		{ IDD_CONSERVATORY_SPELLS, "spells", 230, 194, kInside, "", conservatory_spells },
		{ IDD_CAMPAIGN_PROPERTIES_CARRYOVER, "campaign_properties_carryover", 307, 201, 0, "%title", campaign_properties_carryover },
		{ IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION, "campaign_properties_choose_position", 307, 206, 0, "%title", campaign_properties_choose_position },
	};

	MenuItemTemplate const menu_items[] = {
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_FILE_NEW },
		{ 1, MenuItemKind::Command, ID_FILE_OPEN },
		{ 1, MenuItemKind::Command, ID_FILE_CLOSE },
		{ 1, MenuItemKind::Command, ID_FILE_SAVE },
		{ 1, MenuItemKind::Command, ID_FILE_SAVE_AS },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_FILE_EXPORT_TEXT },
		{ 1, MenuItemKind::Command, ID_FILE_IMPORT_TEXT },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_FILE_MRU_FIRST },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_APP_EXIT },
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_EDIT_UNDO },
		{ 1, MenuItemKind::Command, ID_EDIT_REDO },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_EDIT_CUT },
		{ 1, MenuItemKind::Command, ID_EDIT_COPY },
		{ 1, MenuItemKind::Command, ID_EDIT_PASTE },
		{ 1, MenuItemKind::Command, ID_EDIT_DELETE },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_EDIT_FIND_OBJECT_TYPE },
		{ 1, MenuItemKind::Command, ID_EDIT_FIND_SELECTED_TYPE },
		{ 1, MenuItemKind::Command, ID_EDIT_FIND_NEXT },
		{ 1, MenuItemKind::Command, ID_EDIT_FIND_PREVIOUS },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_EDIT_PROPERTIES },
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_VIEW_ANIMATION },
		{ 1, MenuItemKind::Command, ID_VIEW_UNDERGROUND },
		{ 1, MenuItemKind::Command, ID_VIEW_TILE_GRID },
		{ 1, MenuItemKind::Command, ID_VIEW_PASSABILITY },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_VIEW_TOOLBAR },
		{ 1, MenuItemKind::Command, ID_VIEW_STATUS_BAR },
		{ 1, MenuItemKind::Command, ID_VIEW_MINI_MAP },
		{ 1, MenuItemKind::Command, ID_VIEW_TOOL_OPTIONS },
		{ 1, MenuItemKind::Command, ID_VIEW_OBJECT_PALETTES },
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_TOOLS_SELECTION_TOOL },
		{ 1, MenuItemKind::Command, ID_TOOLS_ERASER },
		{ 1, MenuItemKind::Command, ID_TOOLS_TERRAIN_TOOL },
		{ 1, MenuItemKind::Command, ID_TOOLS_ROAD_TOOL },
		{ 1, MenuItemKind::Command, ID_TOOLS_ROCK_TERRAIN_TOOL },
		{ 1, MenuItemKind::Command, ID_TOOLS_FOREST_MOUNTAIN_TOOL },
		{ 1, MenuItemKind::Command, ID_TOOLS_ELEVATION_TOOL },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_VIEW_CUSTOMIZE },
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_NEW_SCENARIO },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_IMPORT_SCENARIO },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_REMOVE_SCENARIO },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_EXPORT_SCENARIO },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_MOVE_SCENARIO_FORWARD },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_ADD_SECOND_LEVEL },
		{ 1, MenuItemKind::Separator, 0 },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_CAMPAIGN_PROPERTIES },
		{ 1, MenuItemKind::Command, ID_CAMPAIGN_MAP_PROPERTIES },
		{ 0, MenuItemKind::Submenu, 0 },
		{ 1, MenuItemKind::Command, ID_HELP_USING },
		{ 1, MenuItemKind::Command, ID_APP_ABOUT },
	};

	char const* const texts[] = {
		"&File",
		"&New\tCtrl+N",
		"&Open...\tCtrl+O",
		"&Close",
		"&Save\tCtrl+S",
		"Save &As...",
		"&Export Text...\tCtrl+E",
		"&Import Text...\tCtrl+I",
		"Recent File",
		"E&xit",
		"&Edit",
		"&Undo\tCtrl+Z",
		"&Redo\tCtrl-Y",
		"Cu&t\tCtrl+X",
		"&Copy\tCtrl+C",
		"&Paste\tCtrl+V",
		"&Delete\tDelete",
		"&Find...",
		"Find Selected Type\tCtrl+F",
		"Find &Next\tF3",
		"Find Pre&vious\tF2",
		"Pr&operties...\tEnter",
		"&View",
		"&Animation\tCtrl+A",
		"&Underground\tCtrl+U",
		"Tile &Grid\tCtrl+G",
		"Passability\tCtrl+P",
		"&Toolbar",
		"&Status Bar",
		"&Mini-Map",
		"Tool &Options",
		"Object &Palettes",
		"&Tools",
		"&Selection Tool",
		"&Eraser",
		"&Terrain Tool",
		"&Road Tool",
		"Roc&k Terrain Tool",
		"&Forest / Mountain Tool",
		"E&levation Tool",
		"&Customize...",
		"&Campaign",
		"&New Scenario\tCtrl+Alt+N",
		"&Import Scenario...\tCtrl+Alt+I",
		"&Remove Scenario\tCtrl+Alt+R",
		"E&xport Scenario...\tCtrl+Alt+X",
		"Move Scenario &Forward\tCtrl+Alt+F",
		"Move Scenario &Backward\tCtrl+Alt+B",
		"&Add Second Level",
		"&Campaign Properties...\tCtrl-Alt-P",
		"&Map Properties...\tAlt-Enter",
		"&Help",
		"&Contents",
		"&About Campaign Editor...",
	};

	ShortcutTemplate const keys[] = {
		{ { Key('A'), kControl }, ID_VIEW_ANIMATION },
		{ { Key('B'), kControl | kAlt }, ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD },
		{ { Key('C'), kControl }, ID_EDIT_COPY },
		{ { Key('E'), kControl }, ID_FILE_EXPORT_TEXT },
		{ { Key('F'), kControl }, ID_EDIT_FIND_SELECTED_TYPE },
		{ { Key('F'), kControl | kAlt }, ID_CAMPAIGN_MOVE_SCENARIO_FORWARD },
		{ { Key('G'), kControl }, ID_VIEW_TILE_GRID },
		{ { Key('I'), kControl }, ID_FILE_IMPORT_TEXT },
		{ { Key('I'), kControl | kAlt }, ID_CAMPAIGN_IMPORT_SCENARIO },
		{ { Key('N'), kControl }, ID_FILE_NEW },
		{ { Key('N'), kControl | kAlt }, ID_CAMPAIGN_NEW_SCENARIO },
		{ { Key('O'), kControl }, ID_FILE_OPEN },
		{ { Key('P'), kControl }, ID_VIEW_PASSABILITY },
		{ { Key('P'), kControl | kAlt }, ID_CAMPAIGN_CAMPAIGN_PROPERTIES },
		{ { Key('R'), kControl | kAlt }, ID_CAMPAIGN_REMOVE_SCENARIO },
		{ { Key('S'), kControl }, ID_FILE_SAVE },
		{ { Key('U'), kControl }, ID_VIEW_UNDERGROUND },
		{ { Key('V'), kControl }, ID_PASTE_OBJECT },
		{ { Key::Backspace, kAlt }, ID_EDIT_UNDO },
		{ { Key::Delete, kShift }, ID_EDIT_CUT },
		{ { Key::F1, 0 }, ID_HELP_USING },
		{ { Key::F2, 0 }, ID_EDIT_FIND_PREVIOUS },
		{ { Key::F3, 0 }, ID_EDIT_FIND_NEXT },
		{ { Key::F6, 0 }, ID_NEXT_PANE },
		{ { Key::F6, kShift }, ID_PREV_PANE },
		{ { Key::Insert, kControl }, ID_EDIT_COPY },
		{ { Key::Insert, kShift }, ID_EDIT_PASTE },
		{ { Key::Enter, kAlt }, ID_CAMPAIGN_MAP_PROPERTIES },
		{ { Key('X'), kControl }, ID_EDIT_CUT },
		{ { Key('X'), kControl | kAlt }, ID_CAMPAIGN_EXPORT_SCENARIO },
		{ { Key('Y'), kControl }, ID_EDIT_REDO },
		{ { Key('Z'), kControl }, ID_EDIT_UNDO },
		{ { Key::Delete, 0 }, ID_EDIT_DELETE },
	};

	i32 const buttons[] = {
		ID_FILE_NEW,
		ID_FILE_OPEN,
		ID_FILE_SAVE,
		0,
		ID_EDIT_CUT,
		ID_EDIT_COPY,
		ID_EDIT_PASTE,
		0,
		ID_EDIT_UNDO,
		ID_EDIT_REDO,
		0,
		ID_EDIT_PROPERTIES,
		ID_EDIT_DELETE,
		0,
		ID_EDIT_FIND_PREVIOUS,
		ID_EDIT_FIND_OBJECT_TYPE,
		ID_EDIT_FIND_NEXT,
		0,
		ID_VIEW_UNDERGROUND,
		ID_VIEW_TILE_GRID,
		ID_VIEW_PASSABILITY,
		0,
		ID_TOOLS_PLAYER,
		0,
		ID_TOOLS_SELECTION_TOOL,
		ID_TOOLS_ERASER,
		ID_TOOLS_TERRAIN_TOOL,
		ID_TOOLS_ROAD_TOOL,
		ID_TOOLS_ROCK_TERRAIN_TOOL,
		ID_TOOLS_FOREST_MOUNTAIN_TOOL,
		ID_TOOLS_ELEVATION_TOOL,
	};

	StringTemplate const words[] = {
		{ ID_VIEW_TILE_GRID, "Show or hide the tile grid\nToggle Tile Grid" },
		{ ID_TOOLS_SELECTION_TOOL, "Select and manipulate adventure objects\nSelection Tool" },
		{ ID_TOOLS_TERRAIN_TOOL, "Paint terrain\nTerrain Tool" },
		{ ID_VIEW_UNDERGROUND, "Switch between viewing the above-ground and undergound layer\nUnderground" },
		{ ID_VIEW_MINI_MAP, "Show or hide the mini-map\nToggle Mini-Map" },
		{ ID_VIEW_OBJECT_PALETTES, "Show or hide the object palettes\nToggle Object Palettes" },
		{ ID_EDIT_DELETE, "Deletes the selected object(s)\nDelete Object(s)" },
		{ ID_VIEW_TOOL_OPTIONS, "Show or hide the tool options\nToggle Tool Options" },
		{ ID_TOOLS_ELEVATION_TOOL, "Raise or lower terrain\nElevation Tool" },
		{ ID_TOOLS_ROAD_TOOL, "Paint roads\nRoad Tool" },
		{ ID_EDIT_PROPERTIES, "Display the properties of the currently selected object.\nProperties" },
		{ ID_VIEW_ANIMATION, "Turn animations on or off\nToggle Animation" },
		{ ID_TOOLS_ROCK_TERRAIN_TOOL, "Paint rock terrain\nRock Terrain Tool" },
		{ ID_TOOLS_ERASER, "Erase adventure objects\nEraser" },
		{ ID_TOOLS_PLAYER, "Select the current player\nSelect Player" },
		{ ID_VIEW_PASSABILITY, "Show or hide the passability display\nToggle Passability Display" },
		{ ID_CAMPAIGN_REMOVE_SCENARIO, "Remove the selected scenario from the campaign\nRemove Scenario" },
		{ ID_CAMPAIGN_NEW_SCENARIO, "Create a new scenario and add it to the campaign\nCreate New Scenario" },
		{ ID_CAMPAIGN_MAP_PROPERTIES, "Edit map properties\nMap Properties" },
		{ ID_CAMPAIGN_MOVE_SCENARIO_FORWARD, "Move the selected scenario one step toward the beginning of the campaign\nMove Scenario Forward" },
		{ ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD, "Move the selected scenario one step toward the end of the campaign\nMove Scenario Backward" },
		{ ID_CAMPAIGN_IMPORT_SCENARIO, "Import a single scenario from a file and add it to the campaign\nImport Scenario" },
		{ ID_CAMPAIGN_EXPORT_SCENARIO, "Export the selected scenario to a file\nExport Scenario" },
		{ ID_CAMPAIGN_CAMPAIGN_PROPERTIES, "Edit campaign properties\nCampaign Properties" },
		{ ID_FILE_IMPORT_TEXT, "Import Text\nImports text into a campaign from a file" },
		{ ID_FILE_EXPORT_TEXT, "Export Text\nExports text from a campaign to a file" },
		{ ID_EDIT_FIND_PREVIOUS, "Find previous object\nFind Previous (F2)" },
		{ ID_EDIT_FIND_OBJECT_TYPE, "Select object type to find\nSelect Type" },
		{ ID_EDIT_FIND_NEXT, "Find next object\nFind Next (F3)" },
		{ ID_TOOLS_FOREST_MOUNTAIN_TOOL, "Paints forests, mountains, and other objects\nObject Painter" },
		{ ID_FILE_NEW, "Create a new document\nNew" },
		{ ID_FILE_OPEN, "Open an existing document\nOpen" },
		{ ID_FILE_CLOSE, "Close the active document\nClose" },
		{ ID_FILE_SAVE, "Save the active document\nSave" },
		{ ID_FILE_SAVE_AS, "Save the active document with a new name\nSave As" },
		{ ID_FILE_MRU_FIRST, "Open this document" },
		{ ID_EDIT_COPY, "Copy the selection and put it on the Clipboard\nCopy" },
		{ ID_EDIT_CUT, "Cut the selection and put it on the Clipboard\nCut" },
		{ ID_EDIT_PASTE, "Insert Clipboard contents\nPaste" },
		{ ID_EDIT_UNDO, "Undo the last action\nUndo" },
		{ ID_EDIT_REDO, "Redo the previously undone action\nRedo" },
		{ ID_APP_ABOUT, "Display program information, version number and copyright\nAbout" },
		{ ID_APP_EXIT, "Quit the application; prompts to save documents\nExit" },
		{ ID_HELP_USING, "Open the help document\nHelp" },
		{ ID_NEXT_PANE, "Switch to the next window pane\nNext Pane" },
		{ ID_PREV_PANE, "Switch back to the previous window pane\nPrevious Pane" },
		{ ID_VIEW_TOOLBAR, "Show or hide the standard toolbar\nToggle Standard Toolbar" },
		{ ID_VIEW_STATUS_BAR, "Show or hide the status bar\nToggle StatusBar" },
	};

	MenuTemplate const menus[] = { { IDR_CAMPAIGN, "Campaign", menu_items } };
	ShortcutsTemplate const shortcuts[] = { { IDR_MAINFRAME, "Main", keys } };
	ToolbarTemplate const toolbars[] = { { IDR_MAINFRAME, "Main", 16, 15, buttons } };
}

dialogs::Resources const editor::layout = { templates, menus, shortcuts, toolbars, words };
dialogs::Rows<char const*> const editor::menu_texts = texts;
