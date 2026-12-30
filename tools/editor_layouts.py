#!/usr/bin/env python3
"""Writes the campaign editor's tables from the resource script of the original editor.

    tools/editor_layouts.py ENGINE/src/campaign_editor/campaign_editor.rc ENGINE/src/campaign_editor/resource.h

ENGINE is a checkout of the engine branch: this one leaves out the original's window, and its resources with it. Two files
come of it, which nobody edits by hand:

    include/editor/editor_ids.h     the numbers of dialogs, controls and commands, with the names of resource.h
    src/editor/editor_tables.cpp    every dialog, and the menu, the toolbar, the shortcuts and the words for commands

Where the port differs on purpose, the difference and its reason stand in a table here. A style that this script does not know
is an error: nothing of the original gets lost in silence. With --check it writes nothing and fails if the files are not what
it would write.
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IDS = ROOT / 'include/editor/editor_ids.h'
TABLES = ROOT / 'src/editor/editor_tables.cpp'

# --- Names ------------------------------------------------------------------------------------------------------------

# Numbers that the resource script has from Windows and MFC (winuser.h, afxres.h).
STANDARD = {
    'IDC_STATIC': 65535, 'IDOK': 1, 'IDCANCEL': 2, 'IDYES': 6, 'IDNO': 7, 'IDCLOSE': 8,
    'ID_FILE_NEW': 0xE100, 'ID_FILE_OPEN': 0xE101, 'ID_FILE_CLOSE': 0xE102, 'ID_FILE_SAVE': 0xE103,
    'ID_FILE_SAVE_AS': 0xE104, 'ID_FILE_MRU_FIRST': 0xE110, 'ID_FILE_MRU_FILE2': 0xE111, 'ID_FILE_MRU_FILE3': 0xE112,
    'ID_FILE_MRU_FILE4': 0xE113,
    'ID_EDIT_CLEAR': 0xE120, 'ID_EDIT_CLEAR_ALL': 0xE121, 'ID_EDIT_COPY': 0xE122, 'ID_EDIT_CUT': 0xE123,
    'ID_EDIT_FIND': 0xE124, 'ID_EDIT_PASTE': 0xE125, 'ID_EDIT_REPEAT': 0xE128, 'ID_EDIT_REPLACE': 0xE129,
    'ID_EDIT_SELECT_ALL': 0xE12A, 'ID_EDIT_UNDO': 0xE12B, 'ID_EDIT_REDO': 0xE12C,
    'ID_WINDOW_NEW': 0xE130, 'ID_WINDOW_ARRANGE': 0xE131, 'ID_WINDOW_CASCADE': 0xE132, 'ID_WINDOW_TILE_HORZ': 0xE133,
    'ID_WINDOW_TILE_VERT': 0xE134, 'ID_WINDOW_SPLIT': 0xE135,
    'ID_APP_ABOUT': 0xE140, 'ID_APP_EXIT': 0xE141, 'ID_HELP_USING': 0xE144,
    'ID_NEXT_PANE': 0xE150, 'ID_PREV_PANE': 0xE151,
    'ID_VIEW_TOOLBAR': 0xE800, 'ID_VIEW_STATUS_BAR': 0xE801,
}
# Those that include/dialogs/StandardIds.h has already. The others that the tables use go into the editor's own header.
IN_DIALOGS = {
    'IDC_STATIC', 'IDOK', 'IDCANCEL', 'IDYES', 'IDNO', 'IDCLOSE', 'ID_FILE_NEW', 'ID_FILE_OPEN', 'ID_FILE_SAVE',
    'ID_FILE_SAVE_AS', 'ID_EDIT_COPY', 'ID_EDIT_CUT', 'ID_EDIT_FIND', 'ID_EDIT_PASTE', 'ID_EDIT_UNDO', 'ID_EDIT_REDO',
    'ID_APP_ABOUT', 'ID_APP_EXIT', 'ID_VIEW_TOOLBAR', 'ID_VIEW_STATUS_BAR',
}

# Dialogs of the script that no source of the original opens: rests of older versions. resource.h has no name for them.
UNUSED_DIALOGS = {420, 421, 424, 425}

# Several names of resource.h can stand for one number, which then belongs to controls of several dialogs. The tables take
# the first of these names that has the number.
CONTROL_NAMES = [
    'IDC_NAME', 'IDC_SPELLS', 'IDC_POTENTIAL_SPELLS', 'IDC_PATROL_INFO_PANE', 'IDC_RESET_PALETTES', 'IDC_CUSTOM_HERO_NAME',
    'IDC_HERO_SKILLS', 'IDC_SCRIPT_SKILL', 'IDC_SCRIPT_ADJUSTMENT', 'IDC_SCRIPT_SPELL', 'IDC_SCRIPT_OWNER',
    'IDC_MASTERY_BASIC', 'IDC_MASTERY_ADVANCED', 'IDC_MASTERY_EXPERT', 'IDC_MASTERY_MASTER', 'IDC_MASTERY_GRANDMASTER',
    'IDC_SCRIPT_CREATURE_QUANTITY_SPIN', 'IDC_SCRIPT_PLAYER_COLOR', 'IDC_EVENT_MESSAGE', 'IDC_CUSTOM_GARRISON',
    'IDC_AI_IMPORTANCE', 'IDC_CONSERVATORY_SPELLS_PANE', 'IDC_LINK_PANE',
]
# And these, for some dialogs, before those.
CONTROL_NAMES_IN = {
    'IDD_EDIT_OBJECT_PALETTE': ['IDC_PALETTE_PANE'],
    'IDD_ELEVATION_TOOL': ['IDC_ELEVATION_BRUSH_SIZE'],
    'IDD_TOWN_PROPERTIES': ['IDC_CUSTOM_TOWN_NAME'],
    'IDD_CREATE_ARTIFACT': ['IDC_CREATE_ARTIFACT_AMOUNT'],
    'IDD_ARMY_PROPERTIES': ['IDC_SHIP_ALIGNMENT', 'IDC_ARMY_PATROL_INFO_PANE'],
    'IDD_SCRIPT_MATERIAL_ACTION': [
        'IDC_SCRIPT_WOOD_SPIN', 'IDC_SCRIPT_ORE', 'IDC_SCRIPT_ORE_SPIN', 'IDC_SCRIPT_CRYSTAL', 'IDC_SCRIPT_CRYSTAL_SPIN',
        'IDC_SCRIPT_SULFUR', 'IDC_SCRIPT_SULFUR_SPIN', 'IDC_SCRIPT_MERCURY_SPIN', 'IDC_SCRIPT_GEMS', 'IDC_SCRIPT_GEMS_SPIN'],
    'IDD_GATEWAY_PROPERTIES': ['IDC_RANDOM_NAME', 'IDC_CUSTOM_NAME'],
    'IDD_TARGETED_ALIGNMENT_EXPRESSION': ['IDC_SCRIPT_ALIGNMENT'],
    'IDD_BOOLEAN_EXPRESSION_PANE': ['IDC_EXPRESSION_TYPE'],
    'IDD_NUMERIC_EXPRESSION_PANE': ['IDC_EXPRESSION_TYPE'],
    'IDD_QUEST_SITE_MESSAGE': ['IDC_QUEST_MESSAGE'],
    'IDD_MAP_PROPERTIES_OBELISKS': ['IDC_OBELISK_COLOR'],
    'IDD_OBELISK_MATERIAL_REWARD': ['IDC_REWARD_AMOUNT'],
    'IDD_TOWN_SKILLS': ['IDC_TOWN_SKILLS'],
    'IDD_MAP_PROPERTIES_GENERAL': ['IDC_MAP_DESCRIPTION'],
    'IDD_MAP_PROPERTIES_ALLOWED': ['IDC_CUSTOM_ALLOWED'],
    'IDD_RANDOM_MONSTER_STRENGTH': ['IDC_CUSTOM_STRENGTH'],
    'IDD_MAP_PROPERTIES_CUT_SCENE': ['IDC_CUT_SCENE_MESSAGE'],
    'IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS': ['IDC_CARRYOVER_OUT_ARTIFACTS'],
    'IDD_CAMPAIGN_PROPERTIES_NAME': ['IDC_CAMPAIGN_DESCRIPTION'],
    'IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE': [
        'IDC_RESET_OBSTACLE_BRUSHES', 'IDC_COPY_OBSTACLE_BRUSH', 'IDC_IMPORT_OBSTACLE_BRUSH_TEXT'],
    'IDD_OBSTACLE_BRUSH_PROPERTIES': ['IDC_OBSTACLE_BRUSH_DESCRIPTION', 'IDC_OBSTACLE_BRUSH_NAME'],
    'IDD_CONSERVATORY_SPELLS': ['IDC_SPELL_ALIGNMENT'],
}

# A caption "%key" is a key of the game's table strings.campaign_editor.dialogs, first as <name>.key and then as key alone
# (editor::translate_dialog). Here is the name that the original gives with each dialog. It is "" where the captions are all
# of the common part of the table, or no keys, or where the caller has to say it.
TEXTS = {
    'IDD_ABOUTBOX': 'about_box',
    'IDD_NEW_CAMPAIGN': 'new_campaign',
    'IDD_OBJECT_PALETTES': 'object_palettes',
    'IDD_EDIT_OBJECT_PALETTE': 'edit_object_palette',
    'IDD_TERRAIN_TOOL': 'terrain_tool',
    'IDD_ELEVATION_TOOL': 'elevation_tool',
    'IDD_SHRINE_PROPERTIES': 'shrine_properties',
    'IDD_OWNABLE_PROPERTIES': 'ownable_properties',
    'IDD_TOWN_PROPERTIES': 'town_properties_general',
    'IDD_SELECT_SPELL': 'select_spell',
    'IDD_CREATE_ARTIFACT': 'create_artifact',
    'IDD_CREATURE_STACK_PROPERTIES': 'creature_stack_properties',
    'IDD_ARTIFACT_BACKPACK': 'artifact_backpack',
    'IDD_ARMY_TROOPS': 'army_troops',
    'IDD_HERO_PROPERTIES': 'hero_properties_general',
    'IDD_HERO_ARTIFACTS': 'hero_properties_artifacts',
    'IDD_HERO_BACKPACK': 'artifact_backpack',
    'IDD_HERO_SKILLS': 'hero_properties_skills',
    'IDD_SELECT_SKILL': 'select_skill',
    'IDD_HERO_SPELLS': 'hero_properties_spells',
    'IDD_HERO_BONUSES': 'hero_properties_bonuses',
    'IDD_ARMY_PROPERTIES': 'army_properties_general',
    'IDD_TOWN_BUILDINGS': 'town_properties_buildings',
    'IDD_TOWN_SPELLS': 'town_properties_spells',
    'IDD_CREATE_BOOLEAN_EXPRESSION': 'create_script_boolean_expression',
    'IDD_BINARY_EXPRESSION': 'binary_expression',
    'IDD_UNARY_EXPRESSION': '',
    'IDD_SIMPLE_EXPRESSION': '',
    'IDD_SCRIPT_VARIABLE': 'script_variable',
    'IDD_NUMERIC_LITERAL': 'script_numeric_literal',
    'IDD_CREATE_SCRIPT_ACTION': 'create_script_action',
    'IDD_SCRIPT_CONDITIONAL': 'script_conditional',
    'IDD_SCRIPT_SIMPLE': '',
    'IDD_SCRIPT_SIMPLE_PLAYER_ACTION': 'script_simple_player_action',
    'IDD_SCRIPT_QUESTION': 'script_question',
    'IDD_SCRIPT_SET_VARIABLE': 'script_set_variable',
    'IDD_SCRIPT_SET_CONDITION_TEXT': 'script_set_condition_text',
    'IDD_SCRIPT_SEQUENCE': 'script_sequence',
    'IDD_HERO_EVENTS': 'properties_events',
    'IDD_HERO_TIMED_EVENT_LIST': 'event_list',
    'IDD_TOWN_EVENTS': 'properties_events',
    'IDD_TOWN_TIMED_EVENT_LIST': 'event_list',
    'IDD_SCRIPT_DISPLAY_TEXT': 'script_display_text',
    'IDD_SCRIPT_ARTIFACT_ACTION': 'artifact_action',
    'IDD_SCRIPT_ARTIFACT_LIST': 'artifact_backpack',
    'IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE': 'adjust_hero_attribute',
    'IDD_SCRIPT_ADJUST_LUCK_OR_MORALE': 'adjust_luck_or_morale',
    'IDD_SCRIPT_MATERIAL_ACTION': 'script_material_action',
    'IDD_SCRIPT_GIVE_SPELL': 'script_give_spell',
    'IDD_SCRIPT_INCREASE_CUR_MOVEMENT': 'script_increase_cur_movement',
    'IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS': 'adjust_cur_spell_points',
    'IDD_SCRIPT_INCREASE_EXPERIENCE': 'script_increase_experience',
    'IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL': 'script_increase_experience_level',
    'IDD_SCRIPT_CHANGE_OWNER': 'script_change_owner',
    'IDD_SCRIPT_INCREASE_SKILL': 'script_increase_skill',
    'IDD_SCRIPT_GIVE_SKILL': 'script_give_skill',
    'IDD_SCRIPT_CREATURE_ACTION': 'script_creature_action',
    'IDD_MAP_PROPERTIES_EVENTS': 'map_properties_events',
    'IDD_TIMED_EVENT_LIST': 'event_list',
    'IDD_GATEWAY_PROPERTIES': 'gateway_properties',
    'IDD_DELETION_MARKER_PROPERTIES': 'deletion_marker_properties',
    'IDD_SCRIPT_DELETE_ADV_OBJECTS': 'script_delete_adv_objects',
    'IDD_RANDOM_NUMBER': 'script_random_number',
    'IDD_HERO_NAMED_EVENT_LIST': 'event_list',
    'IDD_TOWN_NAMED_EVENT_LIST': 'event_list',
    'IDD_SCRIPT_TRIGGER_EVENT': 'script_trigger_event',
    'IDD_NAMED_EVENT_LIST': 'event_list',
    'IDD_CAN_GIVE_SKILL': 'script_can_give_skill',
    'IDD_SIMPLE_TARGETED_EXPRESSION': 'script_simple_targeted_expression',
    'IDD_TARGETED_ALIGNMENT_EXPRESSION': 'script_targeted_alignment_boolean_expression',
    'IDD_SCRIPT_PLAYER_IS_COLOR': 'script_player_is_color',
    'IDD_TARGETED_HERO_EXPRESSION': 'script_targeted_specific_hero_boolean_expression',
    'IDD_PLAYER_OWNS_TOWN': 'script_player_owns_town',
    'IDD_CREATURES_IN_ARMY': 'script_creatures_in_army',
    'IDD_HERO_SKILL_MASTERY': 'script_hero_skill_mastery',
    'IDD_MATERIAL_QUANTITY': 'script_material_quantity',
    'IDD_SPECIFIC_HERO_EXPRESSION': 'script_specific_hero_boolean_expression',
    'IDD_HAS_ARTIFACT': 'script_has_artifact',
    'IDD_SCRIPT_ADJUST_POPULATION': 'adjust_population',
    'IDD_SCRIPT_BUILD_BUILDING': 'script_build_building',
    'IDD_SCRIPT_COMBAT': 'script_combat',
    'IDD_SCRIPT_COMBAT_TARGET': '',
    'IDD_SCRIPT_COMBAT_TROOPS': '',
    'IDD_SCRIPT_COMBAT_SUBACTIONS': 'script_combat_subactions',
    'IDD_SCRIPT_ACTION_PANE': 'script_action_pane',
    'IDD_EVENT_SCRIPT': 'script_event_properties_script',
    'IDD_TOWN_BUILT_IN_EVENT_LIST': 'built_in_event_list',
    'IDD_HERO_BUILT_IN_EVENT_LIST': 'built_in_event_list',
    'IDD_OWNABLE_TIMED_EVENT': 'ownable_timed_event_properties_general',
    'IDD_OWNABLE_TRIGGERABLE_EVENT': 'ownable_triggerable_event_properties_general',
    'IDD_OWNABLE_BUILT_IN_EVENT': 'ownable_built_in_event_properties_general',
    'IDD_OWNABLE_CONTINUOUS_EVENT': 'ownable_continuous_event_properties_general',
    'IDD_GLOBAL_CUSTOM_EVENT': 'global_custom_event_properties_general',
    'IDD_GLOBAL_TIMED_EVENT': 'global_timed_event_properties_general',
    'IDD_SIGN_PROPERTIES': 'sign_properties',
    'IDD_EVENT_EFFECTS': 'discrete_event_properties_effects',
    # The keyword of the school's type and "_properties", so the caller says it.
    'IDD_SCHOOL_PROPERTIES': '',
    'IDD_PLACED_EVENT_TRIGGER_PROPERTIES': 'placed_event_trigger_properties',
    'IDD_RANDOM_SHRINE_PROPERTIES': 'shrine_properties',
    'IDD_LINKED_OBJECT_PROPERTIES': 'linked_object_properties',
    'IDD_RANDOM_ALTAR_PROPERTIES': 'altar_properties',
    'IDD_GLOBAL_PLACED_EVENT': 'global_placed_event_properties_general',
    'IDD_OBELISK_MARKER_PROPERTIES': 'obelisk_marker_properties',
    'IDD_BOOLEAN_EXPRESSION_PANE': 'script_boolean_expression_pane',
    'IDD_NUMERIC_EXPRESSION_PANE': 'script_numeric_expression_pane',
    'IDD_CREATE_NUMERIC_EXPRESSION': 'create_script_numeric_expression',
    'IDD_QUEST_SITE_PROPERTIES': 'quest_site_properties_general',
    # The caller puts the page's title in place of "%title".
    'IDD_QUEST_SITE_MESSAGE': '',
    'IDD_QUEST_SITE_CONDITION': 'completion_condition_page',
    'IDD_QUEST_SITE_SCRIPT': '',
    'IDD_MAP_PROPERTIES_OBELISKS': 'map_properties_obelisks',
    'IDD_OBELISK_MATERIAL_REWARD': 'obelisk_material_reward_properties',
    'IDD_BAD_TYPE': 'bad_type_dialog',
    'IDD_COMBAT_TROOPS': 'army_troops',
    'IDD_TOWN_TROOPS': 'army_troops',
    'IDD_ARMY_EVENTS': 'properties_events',
    'IDD_ARMY_BUILT_IN_EVENT_LIST': 'built_in_event_list',
    'IDD_ARMY_NAMED_EVENT_LIST': 'event_list',
    'IDD_ARMY_TIMED_EVENT_LIST': 'event_list',
    # The two other kinds of town with skills have names of their own (edit_town.cpp).
    'IDD_TOWN_SKILLS': 'town_properties_skills_random',
    'IDD_MAP_PROPERTIES_GENERAL': 'map_properties_general',
    'IDD_OWNABLE_OWNER': 'ownable_owner',
    'IDD_OWNABLE_SCRIPTABLE_GENERAL': 'ownable_scriptable_properties_general',
    'IDD_OWNABLE_SCRIPTABLE_EVENTS': 'ownable_scriptable_properties_events',
    'IDD_MAP_PROPERTIES_PLAYER': 'map_properties_player',
    'IDD_MAP_PROPERTIES_TEAMS': 'map_properties_teams',
    'IDD_OWNABLE_SCRIPTABLE_EVENT_LIST': 'event_list',
    # Of four pages the first; the others are for spells, skills and artifacts (map_choices.cpp).
    'IDD_MAP_PROPERTIES_ALLOWED': 'map_properties_allowed_heroes',
    'IDD_RANDOM_DWELLING_OWNER': 'random_dwelling_properties_owner',
    'IDD_RANDOM_DWELLING_LINKAGE': 'random_dwelling_properties_linkage',
    'IDD_LINKED_OBJECT_LINK': 'linked_object_link',
    'IDD_RANDOM_MONSTER_PROPERTIES': 'random_monster_properties_general',
    'IDD_GARRISON_PROPERTIES': 'garrisoned_properties_garrison',
    'IDD_GARRISON_EVENTS': 'properties_events',
    'IDD_GARRISON_TROOPS': 'army_troops',
    'IDD_GARRISON_BUILT_IN_EVENT_LIST': 'built_in_event_list',
    'IDD_GARRISON_TIMED_EVENT_LIST': 'event_list',
    'IDD_GARRISON_NAMED_EVENT_LIST': 'event_list',
    'IDD_PATROL_INFO': 'patrol_info_pane',
    'IDD_OWNABLE_GARRISON_PROPERTIES': 'ownable_garrisoned_properties_general',
    'IDD_MAP_PROPERTIES_WINLOSS': 'map_properties_winloss',
    'IDD_NEW_MAP': 'new_map',
    'IDD_RANDOM_MONSTER_STRENGTH': 'strength_page_base',
    'IDD_MAP_PROPERTIES_CUT_SCENE': 'map_properties_cut_scene',
    'IDD_CARRYOVER_HERO_PROPERTIES': 'carryover_hero_properties_general',
    'IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS': 'carryover_artifacts_page',
    'IDD_AI_DATA_PROPERTY_PAGE': 'properties_ai_importance',
    'IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE': 'map_properties_artifact_ai_importance',
    'IDD_ARTIFACT_AI_IMPORTANCE': 'artifact_ai_importance',
    'IDD_CAMPAIGN_PROPERTIES_NAME': 'campaign_properties_name',
    'IDD_ENTER_STRING': 'enter_string',
    'IDD_OBSTACLE_TOOL': 'obstacle_tool',
    'IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE': 'obstacle_brush_customize_page',
    'IDD_OBSTACLE_BRUSH_PROPERTIES': 'obstacle_brush_properties_dialog',
    'IDD_RANDOM_CONSERVATORY_PROPERTIES': 'conservatory_properties',
    'IDD_CONSERVATORY_PROPERTIES': 'conservatory_properties',
    'IDD_CONSERVATORY_SPELLS': 'spells',
    'IDD_CAMPAIGN_PROPERTIES_CARRYOVER': 'campaign_properties_carryover',
    'IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION': 'campaign_properties_choose_position',
}

# --- What the port does another way -----------------------------------------------------------------------------------

# Changes to controls, by dialog and control: another kind, styles to add, a text; and why.
CHANGED_CONTROLS = {
    ('IDD_TOWN_BUILDINGS', 'IDC_BUILDING_TREE'): (
        {'add': ['kThreeStates']}, 'the original gives the tree its three check boxes when it opens (edit_town.cpp)'),
    ('IDD_TOWN_SKILLS', 'IDC_TOWN_SKILLS'): (
        {'add': ['kThreeStates']}, 'so does the class of the list (disabled_check_listbox.cpp)'),
    ('IDD_SCHOOL_PROPERTIES', 'IDC_SCHOOL_SKILLS'): (
        {'add': ['kThreeStates']}, 'the same class'),
    # The icons beside the explanations are pictures of the three states of such a box: the port shows the boxes themselves.
    ('IDD_SCHOOL_PROPERTIES', 'IDI_CHECK_LISTBOX_DISABLED'): (
        {'kind': 'CheckBox', 'add': ['kThreeStates', 'kReadOnly']}, 'a picture of a check box'),
    ('IDD_SCHOOL_PROPERTIES', 'IDI_CHECK_LISTBOX_UNCHECKED'): (
        {'kind': 'CheckBox', 'add': ['kThreeStates', 'kReadOnly']}, 'a picture of a check box'),
    ('IDD_SCHOOL_PROPERTIES', 'IDI_CHECK_LISTBOX_CHECKED'): (
        {'kind': 'CheckBox', 'add': ['kThreeStates', 'kReadOnly']}, 'a picture of a check box'),
    ('IDD_HERO_PROPERTIES', 'IDC_PORTRAIT'): (
        {'kind': 'Picture'}, 'the original puts a control of its own over the empty frame (portrait_control.cpp)'),
    ('IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION', 'IDC_PORTRAIT'): (
        {'kind': 'Picture'}, 'the same control'),
    ('IDD_MAP_PROPERTIES_CUT_SCENE', 'IDC_CUT_SCENE_IMAGE'): (
        {'kind': 'Picture'}, 'the original gives the text a bitmap when it opens (edit_adventure_map.cpp)'),
    ('IDD_BAD_TYPE', 'IDC_BAD_TYPE_ICON'): (
        {'kind': 'Symbol', 'text': 'x'}, "the original loads the system's sign of an error (bad_type_dialog.cpp)"),
}

# Submenus that are left out, and why.
MENU_WITHOUT = {
    'Window': 'one map fills the window; the selectors beside it change to another campaign or scenario',
}
# Items that the menu has more, in front of a command, and why.
MENU_WITH = {
    'ID_EDIT_FIND_NEXT': (
        [('&Find...', 'ID_EDIT_FIND_OBJECT_TYPE'), ('Find Selected Type\\tCtrl+F', 'ID_EDIT_FIND_SELECTED_TYPE')],
        'the original has the first as a box in its toolbar, and the second only as a shortcut'),
}
# Shortcuts that are left out, by their commands, and why.
SHORTCUTS_WITHOUT = {
    32838: 'no source of the original has a handler for it',
}
# Shortcuts that are more, and why.
SHORTCUTS_WITH = [
    ((46, set(), 'ID_EDIT_DELETE'), 'the windows of the original hear this key themselves'),
]

# --- The resource script ----------------------------------------------------------------------------------------------

TOKEN = re.compile(r'"(?:[^"]|"")*"|[^,\s]+|,')


class Problem(Exception):
    pass


def split_row(line):
    """The fields between the commas; a string stays in its quotes."""
    fields = [[]]
    for token in TOKEN.findall(line):
        if token == ',':
            fields.append([])
        else:
            fields[-1].append(token)
    return [' '.join(field) for field in fields]


def is_string(field):
    return field.startswith('"')


def text_of(field):
    if not is_string(field):
        raise Problem(f'{field} is no text')
    return field[1:-1].replace('""', '"')


def number(field, names):
    if re.fullmatch(r'0x[0-9a-fA-F]+|\d+', field):
        return int(field, 0)
    if field in names:
        return names[field]
    raise Problem(f'unknown name {field}')


def style_of(field):
    """0x50020000 | NOT 0x10000000"""
    style = 0
    for part in field.split('|'):
        words = part.split()
        if words[0] == 'NOT':
            style &= ~int(words[1], 0)
        else:
            style |= int(words[0], 0)
    return style


class Script:
    """What the resource script holds, as it stands there."""

    def __init__(self, path, names):
        self.dialogs = []
        self.menus = {}
        self.shortcuts = []
        self.toolbars = []
        self.strings = {}
        self.names = names
        self.lines = [line.rstrip() for line in path.read_text(encoding='cp1252').splitlines()]
        self.place = 0
        while self.place < len(self.lines):
            head = self.next().split()
            kind = head[1] if len(head) > 1 else head[0] if head else ''
            if kind in ('DIALOG', 'DIALOGEX'):
                self.read_dialog(head)
            elif kind == 'MENU':
                self.menus[number(head[0], names)] = self.read_menu()
            elif kind == 'ACCELERATORS':
                self.shortcuts += [self.read_shortcut(line) for line in self.block()]
            elif kind == 'TOOLBAR':
                self.read_toolbar(head)
            elif kind == 'STRINGTABLE':
                for line in self.block():
                    key, text = split_row(line)
                    self.strings[number(key, names)] = text_of(text)

    def next(self):
        self.place += 1
        return self.lines[self.place - 1]

    def block(self):
        """The lines between BEGIN and END."""
        if self.next() != 'BEGIN':
            raise Problem(f'line {self.place}: no BEGIN')
        rows = []
        while (line := self.next()) != 'END':
            rows.append(line.strip())
        return rows

    def read_dialog(self, head):
        x, y, width, height = (int(field.strip(',')) for field in head[2:6])
        dialog = {'id': number(head[0], self.names), 'size': (width, height), 'title': '', 'controls': []}
        while self.lines[self.place] != 'BEGIN':
            word, rest = self.next().split(None, 1)
            if word == 'STYLE':
                dialog['style'] = style_of(rest)
            elif word == 'CAPTION':
                dialog['title'] = text_of(rest)
            elif word != 'FONT':
                raise Problem(f'line {self.place}: {word}')
        for line in self.block():
            word, rest = line.split(None, 1)
            fields = split_row(rest)
            if word != 'CONTROL' or len(fields) not in (8, 9):
                raise Problem(f'dialog {dialog["id"]}: {line}')
            dialog['controls'].append({
                'text': text_of(fields[0]) if is_string(fields[0]) else '',
                'picture': None if is_string(fields[0]) else int(fields[0]),
                'id': number(fields[1], self.names),
                'class': fields[2].strip('"').upper(),
                'style': style_of(fields[3]),
                'units': tuple(int(field) for field in fields[4:8]),
                'extended': int(fields[8], 0) if len(fields) == 9 else 0,
            })
        self.dialogs.append(dialog)

    def read_menu(self):
        """Rows of (level, text, command): a submenu has no command, a separator no text either."""
        rows = []
        if self.next() != 'BEGIN':
            raise Problem(f'line {self.place}: no BEGIN')
        level = 0
        while True:
            line = self.next().strip()
            if line == 'BEGIN':
                level += 1
            elif line == 'END':
                if level == 0:
                    return rows
                level -= 1
            elif line.startswith('POPUP '):
                rows.append((level, text_of(line[6:].strip()), None))
            elif line == 'MENUITEM SEPARATOR':
                rows.append((level, None, None))
            else:
                fields = split_row(line.removeprefix('MENUITEM '))
                rows.append((level, text_of(fields[0]), number(fields[1], self.names)))

    def read_shortcut(self, line):
        fields = split_row(line)
        flags = set(fields[2:])
        if 'VIRTKEY' not in flags or flags - {'VIRTKEY', 'NOINVERT', 'CONTROL', 'ALT', 'SHIFT'}:
            raise Problem(f'shortcut {line}')
        return number(fields[0], self.names), flags - {'VIRTKEY', 'NOINVERT'}, number(fields[1], self.names)

    def read_toolbar(self, head):
        commands = []
        for line in self.block():
            words = line.split()
            commands.append(0 if words == ['SEPARATOR'] else number(words[1], self.names))
        self.toolbars.append((int(head[2].strip(',')), int(head[3]), commands))


# --- From a style of Windows to a kind of control ---------------------------------------------------------------------

WS_POPUP, WS_CHILD, WS_VISIBLE, WS_CAPTION, WS_BORDER = 0x80000000, 0x40000000, 0x10000000, 0xC00000, 0x800000
WS_VSCROLL, WS_HSCROLL, WS_SYSMENU, WS_GROUP, WS_TABSTOP = 0x200000, 0x100000, 0x80000, 0x20000, 0x10000
SCROLLS = WS_VSCROLL | WS_HSCROLL


class Bits:
    """The bits of a style. Every one has to be taken."""

    def __init__(self, style, where):
        self.left = style
        self.where = where

    def take(self, mask):
        found = self.left & mask
        self.left &= ~mask
        return found

    def fail(self, what):
        raise Problem(f'{self.where}: {what}')

    def done(self):
        if self.left:
            self.fail(f'unknown style {self.left:#x}')


def text_kind(bits, control):
    type = bits.take(0x1F)
    if type == 3:
        return 'Picture', []
    if type == 4:
        bits.take(0x1000)  # sunken
        if 1 not in control['units'][2:]:
            bits.fail('a line that is a box')
        return 'Line', []
    if type > 2:
        bits.fail(f'text of type {type}')
    styles = {0: [], 1: ['kCentered'], 2: ['kRightAligned']}[type]
    for mask, name in ((WS_BORDER, 'kFrame'), (0x100, 'kClickable'), (0x200, 'kOneLine')):
        if bits.take(mask):
            styles.append(name)
    bits.take(0x80)  # SS_NOPREFIX: that text has no "&"
    return 'Text', styles


def button_kind(bits, control):
    type = bits.take(0xF)
    # BS_NOTIFY tells of the focus, as every button of the port does. BS_ICON and BS_BITMAP: the picture comes at run time.
    bits.take(0x4000 | 0x40 | 0x80)
    if type in (0, 1):
        return 'PushButton', ['kDefault'] if type else []
    if type in (2, 3):
        # The first does not check itself: its dialog does when it hears the click. The port's box always does.
        return 'CheckBox', []
    if type == 9:
        return 'RadioButton', []
    if type == 7:
        return 'Group', []
    return bits.fail(f'button of type {type}')


def edit_kind(bits, control):
    # ES_AUTOVSCROLL 0x40 and ES_AUTOHSCROLL 0x80: the port's edits scroll by themselves. One of several lines breaks them,
    # where the original's with the second style runs on to the right.
    bits.take(0x40 | 0x80 | SCROLLS)
    styles = []
    for mask, name in ((4, 'kLines'), (0x2000, 'kDigits'), (0x1000, 'kEnterIsText'), (0x800, 'kReadOnly'), (2, 'kRightAligned')):
        if bits.take(mask):
            styles.append(name)
    if not bits.take(WS_BORDER):
        styles.append('kNoFrame')
    return 'Edit', styles


def combo_kind(bits, control):
    type = bits.take(3)
    if type not in (2, 3):
        bits.fail(f'combo of type {type}')
    styles = ['kTyped'] if type == 2 else []
    if bits.take(0x100):
        styles.append('kSorted')
    bits.take(0x40 | SCROLLS)
    return 'Combo', styles


def list_kind(bits, control):
    # LBS_NOTIFY 1, LBS_USETABSTOPS 0x80, LBS_NOINTEGRALHEIGHT 0x100 and LBS_WANTKEYBOARDINPUT 0x400: every list of the port
    # tells its dialog of selections and keys, knows tabs and can cut its last row.
    bits.take(1 | 0x80 | 0x100 | 0x400 | SCROLLS)
    if not bits.take(WS_BORDER):
        bits.fail('a list without a frame')
    styles = ['kSorted'] if bits.take(2) else []
    if bits.take(0x200):
        styles.append('kColumns')
    # The program draws the items: MFC's list with check boxes, or the actions of a script, each as high as its text.
    if bits.take(0x10):
        bits.take(0x40)
        return 'CheckList', styles
    if bits.take(0x20):
        bits.take(0x40)
        styles.append('kTallItems')
    return 'List', styles


def spin_kind(bits, control):
    # UDS_ARROWKEYS 0x20; UDS_NOTHOUSANDS 0x80: the port never sets thousands apart.
    bits.take(0x20 | 0x80)
    inside = bits.take(0x10 | 4 | 2)
    if inside not in (0, 0x16):
        bits.fail('a spin half in its edit')
    return 'Spin', ['kInsideEdit'] if inside else []


def slider_kind(bits, control):
    bits.take(4 | 8)  # where the ticks would be
    return 'Slider', [] if bits.take(0x10) else ['kTicks']


def tree_kind(bits, control):
    bits.take(1 | 4 | 0x800 | WS_BORDER)  # signs and lines at the root, and tips for long items
    return 'Tree', []


def table_kind(bits, control):
    if bits.take(3) != 1 or not bits.take(4):
        bits.fail('not a table with one selected row')
    bits.take(WS_BORDER)
    control['extended'] &= ~0x200  # WS_EX_CLIENTEDGE
    return 'Table', ['kNoHeadings'] if bits.take(0x4000) else []


def tabs_kind(bits, control):
    control['extended'] &= ~0x20  # WS_EX_TRANSPARENT
    return 'TabStrip', []


KINDS = {
    'STATIC': text_kind, 'BUTTON': button_kind, 'EDIT': edit_kind, 'COMBOBOX': combo_kind, 'LISTBOX': list_kind,
    'MSCTLS_UPDOWN32': spin_kind, 'MSCTLS_TRACKBAR32': slider_kind, 'SYSTREEVIEW32': tree_kind, 'SYSLISTVIEW32': table_kind,
    'SYSTABCONTROL32': tabs_kind,
}


def control_kind(control, where):
    """The kind of the port's control and its styles."""
    bits = Bits(control['style'], where)
    if not bits.take(WS_CHILD):
        bits.fail('no child')
    before = [] if bits.take(WS_VISIBLE) else ['kHidden']
    if bits.take(WS_GROUP):
        before.append('kGroupStart')
    stop = bits.take(WS_TABSTOP)
    if control['class'] not in KINDS:
        bits.fail(f'class {control["class"]}')
    kind, styles = KINDS[control['class']](bits, control)
    bits.done()
    if control['extended']:
        bits.fail(f'unknown extended style {control["extended"]:#x}')
    # The Tab key stops at these by itself (dialogs/Resources.h). A spin is no stop, and radio buttons find theirs.
    if kind in ('Edit', 'Combo', 'List', 'CheckList', 'PushButton'):
        if not stop:
            before.append('kNoTabStop')
    elif stop and kind not in ('RadioButton', 'Spin'):
        before.append('kTabStop')
    return kind, before + styles


def dialog_styles(dialog, where):
    bits = Bits(dialog['style'], where)
    bits.take(0x40 | 0x80 | 0x400)  # DS_SETFONT, DS_MODALFRAME, DS_CONTROL
    visible = bits.take(WS_VISIBLE)
    if bits.take(WS_CHILD):
        bits.done()
        return ['kInside'] if visible else ['kHidden', 'kInside']
    if not bits.take(WS_POPUP) or bits.take(WS_CAPTION) != WS_CAPTION:
        bits.fail('a window of another kind')
    styles = [] if bits.take(WS_SYSMENU) else ['kNoClose']
    bits.done()
    return styles


# --- The tables -------------------------------------------------------------------------------------------------------

def read_names(path):
    """The names of resource.h and their numbers, in its order."""
    rows = []
    for line in path.read_text(encoding='cp1252').splitlines():
        match = re.fullmatch(r'#define (\w+)\s+(\d+)(\s*//.*)?', line)
        if match:
            rows.append((match.group(1), int(match.group(2))))
        elif line.startswith('#define') and line != '#define RESOURCE_H':
            raise Problem(f'{path}: {line}')
    return rows


def quoted(text):
    """A string of the script as one of C++. \\t and \\n mean the same in both."""
    if not text.isascii():
        raise Problem(f'letters beyond ASCII in "{text}"')
    return '"' + text.replace('"', '\\"') + '"'


def joined(styles):
    return ' | '.join(styles) or '0'


def table(kind, name, rows):
    return [f'\t{kind} const {name}[] = {{', *(f'\t\t{row},' for row in rows), '\t};', '']


class Tables:
    def __init__(self, script, rows):
        self.script = script
        self.rows = rows
        self.used = set()
        self.changed = set()
        self.names = {}
        for name, value in rows:
            self.names.setdefault(value, []).append(name)
        self.commands = {value: name for name, value in rows if name.startswith('ID_')}
        self.commands.update((value, name) for name, value in STANDARD.items())

    def command(self, value):
        if value not in self.commands:
            raise Problem(f'no name for command {value}')
        self.used.add(self.commands[value])
        return self.commands[value]

    def named(self, value, *starts):
        return [name for name in self.names.get(value, []) if name.startswith(starts)]

    def control_name(self, control, dialog):
        # A picture of the resources has no number of its own: it gets the picture's.
        if control['picture'] is not None:
            return (self.named(control['picture'], 'IDI_', 'IDR_') or [str(control['picture'])])[0]
        value = control['id']
        for name in ('IDC_STATIC', 'IDOK', 'IDCANCEL', 'IDYES', 'IDNO', 'IDCLOSE'):
            if STANDARD[name] == value:
                return name
        names = self.named(value, 'IDC_')
        if len(names) < 2:
            return names[0] if names else str(value)
        for name in CONTROL_NAMES_IN.get(dialog, []) + CONTROL_NAMES:
            if name in names:
                return name
        raise Problem(f'{dialog}: which of the names {names}?')

    def control(self, control, dialog):
        kind, styles = control_kind(control, f'dialog {dialog}, control {control["id"]}')
        name = self.control_name(control, dialog)
        text = control['text']
        if (dialog, name) in CHANGED_CONTROLS:
            self.changed.add((dialog, name))
            change = CHANGED_CONTROLS[dialog, name][0]
            kind = change.get('kind', kind)
            styles += change.get('add', [])
            text = change.get('text', text)
        units = ', '.join(str(unit) for unit in control['units'])
        return f'{{ Kind::{kind}, {name}, {{ {units} }}, {joined(styles)}, {quoted(text)} }}'

    def dialogs(self):
        lines = []
        rows = []
        for dialog in sorted(self.script.dialogs, key=lambda row: row['id']):
            names = self.named(dialog['id'], 'IDD_')
            if len(names) != (dialog['id'] not in UNUSED_DIALOGS):
                raise Problem(f'dialog {dialog["id"]} has the names {names}')
            name = names[0] if names else str(dialog['id'])
            array = name.removeprefix('IDD_').lower() if names else f'unused_{name}'
            if names and name not in TEXTS:
                raise Problem(f'{name}: what is the name of its texts?')
            controls = [self.control(control, name) for control in dialog['controls']]
            if controls:
                lines += table('ControlTemplate', array, controls)
            width, height = dialog['size']
            rows.append(f'{{ {name}, {quoted(TEXTS.get(name, ""))}, {width}, {height}, '
                        f'{joined(dialog_styles(dialog, name))}, {quoted(dialog["title"])}, {array if controls else "{}"} }}')
        return lines + table('DialogTemplate', 'templates', rows)

    def menu(self):
        rows = []
        without = None  # the level of a submenu that is left out
        for level, text, command in self.script.menus[129]:
            if without is not None and level > without:
                continue
            without = level if text and text.replace('&', '') in MENU_WITHOUT else None
            if without is not None:
                continue
            name = None if command is None else self.command(command)
            for more in MENU_WITH.get(name, ([], ''))[0]:
                rows.append((level, *more))
                self.used.add(more[1])
            rows.append((level, text, name))
        items = []
        texts = []
        for level, text, command in rows:
            kind = 'Command' if command else 'Submenu' if text else 'Separator'
            items.append(f'{{ {level}, MenuItemKind::{kind}, {command or 0} }}')
            if text:
                texts.append(quoted(text))
        return table('MenuItemTemplate', 'menu_items', items) + table('char const*', 'texts', texts)

    def shortcuts(self):
        pressed = [(key, flags, self.command(command)) for key, flags, command in self.script.shortcuts
                   if command not in SHORTCUTS_WITHOUT]
        rows = []
        for key, flags, name in pressed + [shortcut for shortcut, _ in SHORTCUTS_WITH]:
            modifiers = [style for flag, style in (('CONTROL', 'kControl'), ('SHIFT', 'kShift'), ('ALT', 'kAlt')) if flag in flags]
            rows.append(f'{{ {{ {self.key(key)}, {joined(modifiers)} }}, {name} }}')
        return table('ShortcutTemplate', 'keys', rows)

    @staticmethod
    def key(value):
        named = {8: 'Backspace', 13: 'Enter', 45: 'Insert', 46: 'Delete'}
        if value in named:
            return f'Key::{named[value]}'
        if 112 <= value <= 123:
            return f'Key::F{value - 111}'
        if chr(value).isalnum():
            return f"Key('{chr(value)}')"
        raise Problem(f'key {value}')

    def toolbar(self):
        (self.picture_width, self.picture_height, commands), = self.script.toolbars
        return table('i32', 'buttons', [self.command(command) if command else '0' for command in commands])

    def words(self):
        return table('StringTemplate', 'words', [f'{{ {self.commands[value]}, {quoted(text)} }}'
                                                  for value, text in sorted(self.script.strings.items())
                                                  if self.commands.get(value) in self.used])

    def source(self):
        lines = [
            '// The dialogs, the menu, the shortcuts and the toolbar of the original editor, and the words for its commands: up to',
            '// the line end for the status bar, and behind it for the toolbar.',
            '//',
            '// Written by tools/editor_layouts.py from the resources of the engine branch. Do not edit it: change the script.',
            '#include "precompiled.h"', '', '#include "editor_layout.h"', '', 'namespace', '{', '\tusing namespace dialogs;', '',
            *self.dialogs(), *self.menu(), *self.shortcuts(), *self.toolbar(), *self.words(),
            '\tMenuTemplate const menus[] = { { IDR_CAMPAIGN, "Campaign", menu_items } };',
            '\tShortcutsTemplate const shortcuts[] = { { IDR_MAINFRAME, "Main", keys } };',
            f'\tToolbarTemplate const toolbars[] = {{ {{ IDR_MAINFRAME, "Main", {self.picture_width}, {self.picture_height}, '
            'buttons } };',
            '}', '',
            'dialogs::Resources const editor::layout = { templates, menus, shortcuts, toolbars, words };',
            'dialogs::Rows<char const*> const editor::menu_texts = texts;', '',
        ]
        if unused := set(CHANGED_CONTROLS) - self.changed:
            raise Problem(f'there is nothing to change in {unused}')
        return '\n'.join(lines)

    def header(self):
        rows = self.rows + [(name, value) for name, value in STANDARD.items() if name in self.used and name not in IN_DIALOGS]
        lines = [
            '// The numbers of the original editor, with the names that the engine branch gives them in resource.h. One number can',
            '// belong to controls of several dialogs.',
            '//',
            '// Written by tools/editor_layouts.py. Do not edit it: change the script.',
            '#ifndef EDITOR_IDS_H', '#define EDITOR_IDS_H', '', '#include "dialogs/StandardIds.h"', '#include "fixed_ints.h"', '',
            'enum : i32', '{',
        ]
        before = rows[0][0].split('_')[0]
        for name, value in rows:
            if name.split('_')[0] != before:
                before = name.split('_')[0]
                lines.append('')
            lines.append(f'\t{name} = {value},')
        return '\n'.join(lines + ['};', '', '#endif', ''])


def main():
    options = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    options.add_argument('script', type=Path, help='campaign_editor.rc of the engine branch')
    options.add_argument('names', type=Path, help='its resource.h')
    options.add_argument('--check', action='store_true', help='only compare the files with what would be written')
    given = options.parse_args()
    try:
        rows = read_names(given.names)
        script = Script(given.script, {**STANDARD, **dict(rows)})
        tables = Tables(script, rows)
        files = {TABLES: tables.source(), IDS: tables.header()}
    except Problem as problem:
        sys.exit(f'editor_layouts.py: {problem}')
    changed = [path for path, text in files.items() if not path.exists() or path.read_text(encoding='utf-8') != text]
    if given.check and changed:
        sys.exit('Not as the script writes them: ' + ', '.join(str(path.relative_to(ROOT)) for path in changed))
    for path in changed:
        path.write_text(files[path], encoding='utf-8')
        print(path.relative_to(ROOT))
    print(f'{len(script.dialogs)} dialogs, {sum(len(dialog["controls"]) for dialog in script.dialogs)} controls')


if __name__ == '__main__':
    main()
