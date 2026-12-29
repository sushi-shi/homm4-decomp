// Dialog units and command numbers from the campaign editor resources.
// The campaign_editor.dialogs table in the installed game supplies the texts.
#include "precompiled.h"

#include "editor_layout.h"

#include <algorithm>
#include <string>

#include "dialogs/Dialog.h"
#include "dialogs/MainWindow.h"
#include "pointer_cache.h"
#include "string_table.h"

namespace
{
	using namespace dialogs;

	ControlTemplate const about_box[] = {
		{ Kind::Picture, IDC_STATIC, { 11, 17, 20, 20 }, 0, "" },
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
		{ Kind::List, IDC_SPELLS, { 7, 17, 115, 114 }, kSorted, "" },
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
		{ Kind::Text, IDC_CREATE_ARTIFACT_AMOUNT_LABEL, { 10, 125, 15, 10 }, kGroupStart, "%amount_label" },
		{ Kind::Edit, IDC_CREATE_ARTIFACT_AMOUNT, { 30, 125, 50, 12 }, kDigits, "" },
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
		{ Kind::Combo, IDC_BOAT_TYPE, { 79, 22, 90, 100 }, 0, "" },
		{ Kind::Text, IDC_PANE, { 7, 41, 216, 77 }, kGroupStart | kFrame, "" },
		{ Kind::Text, IDC_ARMY_PATROL_INFO_PANE, { 7, 122, 216, 67 }, kGroupStart | kFrame, "" },
		{ Kind::CheckBox, IDC_ADD_START_CREATURES, { 15, 195, 135, 10 }, kTabStop, "%give_starting_troops_label" },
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
		{ Kind::Text, IDC_STATIC, { 7, 23, 216, 1 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 114, 28, 1, 159 }, kGroupStart, "" },
		{ Kind::Text, IDC_STATIC, { 7, 28, 100, 8 }, kGroupStart, "%required_spells_label" },
		{ Kind::CheckList, IDC_REQUIRED_SPELLS, { 7, 38, 100, 149 }, kSorted, "" },
		{ Kind::Text, IDC_STATIC, { 122, 28, 101, 8 }, kGroupStart, "%potential_spells_label" },
		{ Kind::CheckList, IDC_POTENTIAL_SPELLS, { 122, 38, 101, 149 }, kSorted, "" },
	};

	ControlTemplate const sign_properties[] = {
		{ Kind::PushButton, IDOK, { 64, 231, 50, 14 }, kDefault, "%ok_button" },
		{ Kind::PushButton, IDCANCEL, { 130, 231, 50, 14 }, 0, "%cancel_button" },
		{ Kind::Edit, IDC_MESSAGE, { 15, 25, 215, 186 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 15, 10, 215, 10 }, kGroupStart, "%message_label" },
	};

	ControlTemplate const town_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 200, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 20, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 62, 50, 14 }, 0, "%remove_all_button" },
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

	ControlTemplate const map_properties_allowed[] = {
		{ Kind::CheckList, IDC_ALLOWED_LIST, { 10, 15, 220, 170 }, kSorted | kColumns, "" },
		{ Kind::CheckBox, IDC_CUSTOM_ALLOWED, { 5, 5, 180, 10 }, kTabStop, "%custom_label" },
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

	ControlTemplate const garrison_properties[] = {
		{ Kind::CheckBox, IDC_CUSTOM_GARRISON, { 5, 10, 85, 10 }, kTabStop, "%custom_label" },
		{ Kind::Text, IDC_PANE, { 5, 20, 216, 77 }, kGroupStart | kFrame, "" },
	};

	ControlTemplate const garrison_troops[] = {
		{ Kind::List, IDC_ARMY_TROOPS_LIST, { 0, 0, 200, 59 }, 0, "" },
		{ Kind::PushButton, IDC_NEW_EDIT_BUTTON, { 20, 62, 50, 14 }, 0, "%new_edit_button" },
		{ Kind::PushButton, IDC_REMOVE_BUTTON, { 75, 62, 50, 14 }, 0, "%remove_button" },
		{ Kind::PushButton, IDC_REMOVE_ALL_BUTTON, { 130, 62, 50, 14 }, 0, "%remove_all_button" },
	};

	ControlTemplate const ownable_garrison_properties[] = {
		{ Kind::Text, IDC_STATIC, { 5, 5, 50, 10 }, kGroupStart, "%owner_label" },
		{ Kind::Combo, IDC_OWNER, { 55, 5, 85, 85 }, 0, "" },
		{ Kind::CheckBox, IDC_CUSTOM_GARRISON, { 5, 30, 85, 10 }, kTabStop, "%custom_label" },
		{ Kind::Text, IDC_PANE, { 5, 40, 216, 77 }, kGroupStart | kFrame, "" },
		{ Kind::CheckBox, IDC_CAN_REMOVE_GARRISON, { 5, 125, 200, 10 }, kTabStop, "%can_remove_label" },
	};

	ControlTemplate const map_properties_winloss[] = {
		{ Kind::CheckBox, IDC_STANDARD_VICTORY, { 7, 7, 225, 10 }, kTabStop, "%enable_standard_victory_checkbox" },
		{ Kind::CheckBox, IDC_CUSTOM_VICTORY, { 7, 19, 225, 10 }, kTabStop, "%victory_customize_checkbox" },
		{ Kind::Edit, IDC_VICTORY_CONDITION, { 13, 29, 219, 75 }, kLines | kEnterIsText, "" },
		{ Kind::Text, IDC_STATIC, { 7, 108, 225, 1 }, kGroupStart, "" },
		{ Kind::CheckBox, IDC_CUSTOM_LOSS, { 7, 113, 225, 10 }, kTabStop, "%loss_customize_checkbox" },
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

	DialogTemplate const templates[] = {
		{ IDD_ABOUTBOX, "about_box", 235, 55, 0, "%title", about_box },
		{ IDD_NEW_CAMPAIGN, "new_campaign", 214, 111, 0, "%title", new_campaign },
		{ IDD_TERRAIN_TOOL, "terrain_tool", 100, 87, kInside, "", terrain_tool },
		{ IDD_ELEVATION_TOOL, "elevation_tool", 100, 87, kInside, "", elevation_tool },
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
		{ IDD_SIGN_PROPERTIES, "sign_properties", 245, 252, 0, "%title", sign_properties },
		{ IDD_TOWN_TROOPS, "army_troops", 200, 77, kInside, "", town_troops },
		{ IDD_TOWN_SKILLS, "town_properties_skills_random", 230, 202, 0, "%title", town_skills },
		{ IDD_MAP_PROPERTIES_GENERAL, "map_properties_general", 239, 206, 0, "%title", map_properties_general },
		{ IDD_OWNABLE_OWNER, "ownable_owner", 91, 98, kInside, "", ownable_owner },
		{ IDD_OWNABLE_SCRIPTABLE_GENERAL, "ownable_scriptable_properties_general", 230, 146, 0, "%title", ownable_scriptable_general },
		{ IDD_MAP_PROPERTIES_PLAYER, "map_properties_player", 199, 207, 0, "%title", map_properties_player },
		{ IDD_MAP_PROPERTIES_TEAMS, "map_properties_teams", 179, 177, 0, "%title", map_properties_teams },
		{ IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_heroes", 239, 197, 0, "%title", map_properties_allowed },
		{ IDD_PATROL_INFO, "patrol_info_pane", 216, 67, kInside, "", patrol_info },
		{ IDD_GARRISON_PROPERTIES, "garrisoned_properties_garrison", 230, 107, 0, "%title", garrison_properties },
		{ IDD_GARRISON_TROOPS, "army_troops", 200, 77, kInside, "", garrison_troops },
		{ IDD_OWNABLE_GARRISON_PROPERTIES, "ownable_garrisoned_properties_general", 230, 147, 0, "%title", ownable_garrison_properties },
		{ IDD_MAP_PROPERTIES_WINLOSS, "map_properties_winloss", 239, 206, 0, "%title", map_properties_winloss },
		{ IDD_NEW_MAP, "new_map", 214, 68, 0, "%title", new_map },
		{ IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS, "carryover_artifacts_page", 239, 197, 0, "%title", map_properties_carryover_artifacts },
		{ IDD_AI_DATA_PROPERTY_PAGE, "properties_ai_importance", 169, 52, 0, "%title", ai_data_property_page },
		{ IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE, "map_properties_artifact_ai_importance", 234, 197, 0, "%title", map_properties_artifact_ai_importance },
		{ IDD_ARTIFACT_AI_IMPORTANCE, "artifact_ai_importance", 186, 157, 0, "%title", artifact_ai_importance },
		{ IDD_CAMPAIGN_PROPERTIES_NAME, "campaign_properties_name", 307, 201, 0, "%title", campaign_properties_name },
		{ IDD_OBSTACLE_TOOL, "obstacle_tool", 100, 71, kInside, "", obstacle_tool },
	};

	MenuItemTemplate const commands[] = {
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

	char const* const labels[] = {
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
		{ { Key::Delete, 0 }, ID_EDIT_DELETE },
		{ { Key(65), kControl }, ID_VIEW_ANIMATION },
		{ { Key(66), kControl | kAlt }, ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD },
		{ { Key(67), kControl }, ID_EDIT_COPY },
		{ { Key(69), kControl }, ID_FILE_EXPORT_TEXT },
		{ { Key(70), kControl }, ID_EDIT_FIND_SELECTED_TYPE },
		{ { Key(70), kControl | kAlt }, ID_CAMPAIGN_MOVE_SCENARIO_FORWARD },
		{ { Key(71), kControl }, ID_VIEW_TILE_GRID },
		{ { Key(73), kControl }, ID_FILE_IMPORT_TEXT },
		{ { Key(73), kControl | kAlt }, ID_CAMPAIGN_IMPORT_SCENARIO },
		{ { Key(78), kControl }, ID_FILE_NEW },
		{ { Key(78), kControl | kAlt }, ID_CAMPAIGN_NEW_SCENARIO },
		{ { Key(79), kControl }, ID_FILE_OPEN },
		{ { Key(80), kControl }, ID_VIEW_PASSABILITY },
		{ { Key(80), kControl | kAlt }, ID_CAMPAIGN_CAMPAIGN_PROPERTIES },
		{ { Key(82), kControl | kAlt }, ID_CAMPAIGN_REMOVE_SCENARIO },
		{ { Key(83), kControl }, ID_FILE_SAVE },
		{ { Key(85), kControl }, ID_VIEW_UNDERGROUND },
		{ { Key(86), kControl }, ID_EDIT_PASTE },
		{ { Key(8), kAlt }, ID_EDIT_UNDO },
		{ { Key(46), kShift }, ID_EDIT_CUT },
		{ { Key(112), 0 }, ID_HELP_USING },
		{ { Key(113), 0 }, ID_EDIT_FIND_PREVIOUS },
		{ { Key(114), 0 }, ID_EDIT_FIND_NEXT },
		{ { Key(117), 0 }, ID_NEXT_PANE },
		{ { Key(117), kShift }, ID_PREV_PANE },
		{ { Key(45), kControl }, ID_EDIT_COPY },
		{ { Key(45), kShift }, ID_EDIT_PASTE },
		{ { Key(13), kAlt }, ID_CAMPAIGN_MAP_PROPERTIES },
		{ { Key(88), kControl }, ID_EDIT_CUT },
		{ { Key(88), kControl | kAlt }, ID_CAMPAIGN_EXPORT_SCENARIO },
		{ { Key(89), kControl }, ID_EDIT_REDO },
		{ { Key(90), kControl }, ID_EDIT_UNDO },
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
	MenuTemplate const menus[] = { { IDR_CAMPAIGN, "Campaign", commands } };
	ShortcutsTemplate const shortcuts[] = { { IDR_MAINFRAME, "Main", keys } };
	ToolbarTemplate const toolbars[] = { { IDR_MAINFRAME, "Main", 16, 15, buttons } };

	std::string translate(t_string_table const& table, std::string const& name, std::string const& text)
	{
		if (text.empty() || text[0] != '%')
			return text;
		std::string key = text.substr(1);

		if (key.starts_with('%'))
			return key;
		auto match = table.find(name + "." + key);

		if (match == table.end())
			match = table.find(key);
		return match == table.end() ? text : match->second;
	}
}

dialogs::Resources const editor::layout = { templates, menus, shortcuts, toolbars, {} };

void editor::translate_dialog(dialogs::Dialog& dialog, std::string name)
{
	t_pointer_cache<t_string_table> cache("campaign_editor.dialogs");
	auto table = cache.get();

	if (!table.get())
		throw std::runtime_error("Missing campaign_editor.dialogs in the installed game.");
	if (name.empty())
		name = layout.dialog(dialog.id()).name;

	dialog.setText(translate(*table, name, dialog.text()));
	for (auto* control : dialog.children())
		control->setText(translate(*table, name, control->text()));
}

void editor::label_menu(dialogs::Menu& menu)
{
	auto label = std::begin(labels);

	for (auto& item : menu.items())
	{
		item.text = *label++;
		for (auto& child : item.submenu->items())
			if (child.kind != dialogs::MenuItemKind::Separator)
				child.text = *label++;
	}
}

std::string editor::command_text(i32 id)
{
	auto label = std::begin(labels);

	for (auto const& item : commands)
	{
		if (item.kind == dialogs::MenuItemKind::Separator)
			continue;
		std::string text = *label++;

		if (item.command == id)
		{
			text = text.substr(0, text.find('\t'));
			std::erase(text, '&');
			return text;
		}
	}
	return id == ID_TOOLS_PLAYER ? "Player" : "";
}
