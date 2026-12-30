#include "precompiled.h"

#include "dialog_cheat.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "cheat_commands.h"
#include "external_string.h"
#include "standard_fonts.h"
#include "string_insensitive_compare.h"
#include "text_edit_window.h"

static int const k_width = 300;
static int const k_height = 50;

namespace
{
// The words that a player types for the cheats. They are texts of the game, so a translation
// can have its own.
t_external_string const k_text_free_materials("free_materials.cheats");
t_external_string const k_text_auto_play("auto_play.cheats");
t_external_string const k_text_win_combat("win_combat.cheats");
t_external_string const k_text_lose_combat("lose_combat.cheats");
t_external_string const k_text_elven_chainmail("elven_chainmail.cheats");
t_external_string const k_text_dagger_of_despair("dagger_of_despair.cheats");
t_external_string const k_text_sword_of_the_gods("sword_of_the_gods.cheats");
t_external_string const k_text_ring_of_greater_negation("ring_of_greater_negation.cheats");
t_external_string const k_text_crusaders("crusaders.cheats");
t_external_string const k_text_champions("champions.cheats");
t_external_string const k_text_minotaur("minotaur.cheats");
t_external_string const k_text_angels("angels.cheats");
t_external_string const k_text_dwarves("dwarves.cheats");
t_external_string const k_text_magi("magi.cheats");
t_external_string const k_text_titans("titans.cheats");
t_external_string const k_text_vampires("vampires.cheats");
t_external_string const k_text_devils("devils.cheats");
t_external_string const k_text_trolls("trolls.cheats");
t_external_string const k_text_nightmares("nightmares.cheats");
t_external_string const k_text_black_dragons("black_dragons.cheats");
t_external_string const k_text_sprites("sprites.cheats");
t_external_string const k_text_wolves("wolves.cheats");
t_external_string const k_text_elves("elves.cheats");
t_external_string const k_text_unicorn("unicorn.cheats");
t_external_string const k_text_phoenix("phoenix.cheats");
t_external_string const k_text_ogre_magi("ogre_magi.cheats");
t_external_string const k_text_behemoth("behemoth.cheats");
t_external_string const k_text_sea_monster("sea_monster.cheats");
t_external_string const k_text_shroud_fow("shroud_fow.cheats");
t_external_string const k_text_gain_skill("gain_skill.cheats");
t_external_string const k_text_increase_level("increase_level.cheats");
t_external_string const k_text_learn_spells("learn_spells.cheats");
t_external_string const k_text_lose_scenario("lose_scenario.cheats");
t_external_string const k_text_unlimited_movement("unlimited_movement.cheats");
t_external_string const k_text_win_scenario("win_scenario.cheats");
t_external_string const k_text_max_luck("max_luck.cheats");
t_external_string const k_text_max_morale("max_morale.cheats");
t_external_string const k_text_reveal_puzzle_map("reveal_puzzle_map.cheats");
t_external_string const k_text_tattooed_white_trash("tatooed_white_trash.cheats");
t_external_string const k_text_build_all_buildings("build_all_buildings.cheats");
t_external_string const k_text_access_cheat_menu("access_cheat_menu.cheats");
t_external_string const k_text_old_man_jack("old_man_jack.cheats");
}

t_dialog_cheat::t_dialog_cheat(t_window* window, t_adventure_map* map)
	: t_window(k_invisible, window), m_window(window), m_map(map)
{
	t_screen_rect                    rect;
	t_screen_point                   center;
	t_handler_1<t_text_edit_window*> handler;

	if (window == NULL)
		window = get_main_window();
	rect = get_main_window()->get_screen_rect();

	center.x = rect.width() / 2;
	center.y = rect.height() / 2;

	rect.top = center.y - k_height / 2;
	rect.bottom = center.y + k_height / 2;
	rect.left = center.x - k_width / 2;
	rect.right = center.x + k_width / 2;
	init(rect);
	m_edit_window = new t_text_edit_window(get_font(30), rect, window, "", t_pixel_24(140, 245, 175));
	m_edit_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
	handler = bound_handler(*this, &t_dialog_cheat::cheat_input_change);
	m_edit_window->set_change_handler(handler);
	handler = bound_handler(*this, &t_dialog_cheat::cheat_input_finished);
	m_edit_window->set_end_edit_handler(handler);
	m_edit_window->set_justification(k_justify_center);
	m_edit_window->set_center_vertical();
	m_edit_window->begin_edit();
}

void t_dialog_cheat::cheat_input_change(t_text_edit_window* window)
{
}

// The player has ended the input: the window closes and the text is compared with the words
// for the cheats, without regard to case. A match marks the map as one of a cheater and goes
// to the window behind as a command of its menu. Any other text does nothing, and so does
// every text if there is no such window.
void t_dialog_cheat::cheat_input_finished(t_text_edit_window* window)
{
	std::string text = m_edit_window->get_text();

	m_edit_window->close();
	m_edit_window = NULL;
	close();
	if (!m_window)
		return;
	if (string_insensitive_compare(text, k_text_free_materials) == 0)
		do_cheat(k_cheat_free_materials);
	else if (string_insensitive_compare(text, k_text_auto_play) == 0)
		do_cheat(k_cheat_auto_play);
	else if (string_insensitive_compare(text, k_text_win_combat) == 0)
		do_cheat(k_cheat_win_combat);
	else if (string_insensitive_compare(text, k_text_lose_combat) == 0)
		do_cheat(k_cheat_lose_combat);
	else if (string_insensitive_compare(text, k_text_elven_chainmail) == 0)
		do_cheat(k_cheat_elven_chainmail);
	else if (string_insensitive_compare(text, k_text_dagger_of_despair) == 0)
		do_cheat(k_cheat_dagger_of_despair);
	else if (string_insensitive_compare(text, k_text_sword_of_the_gods) == 0)
		do_cheat(k_cheat_sword_of_the_gods);
	else if (string_insensitive_compare(text, k_text_ring_of_greater_negation) == 0)
		do_cheat(k_cheat_ring_of_greater_negation);
	else if (string_insensitive_compare(text, k_text_crusaders) == 0)
		do_cheat(k_cheat_crusaders);
	else if (string_insensitive_compare(text, k_text_champions) == 0)
		do_cheat(k_cheat_champions);
	else if (string_insensitive_compare(text, k_text_angels) == 0)
		do_cheat(k_cheat_angels);
	else if (string_insensitive_compare(text, k_text_dwarves) == 0)
		do_cheat(k_cheat_dwarves);
	else if (string_insensitive_compare(text, k_text_minotaur) == 0)
		do_cheat(k_cheat_minotaur);
	else if (string_insensitive_compare(text, k_text_magi) == 0)
		do_cheat(k_cheat_magi);
	else if (string_insensitive_compare(text, k_text_titans) == 0)
		do_cheat(k_cheat_titans);
	else if (string_insensitive_compare(text, k_text_vampires) == 0)
		do_cheat(k_cheat_vampires);
	else if (string_insensitive_compare(text, k_text_devils) == 0)
		do_cheat(k_cheat_devils);
	else if (string_insensitive_compare(text, k_text_trolls) == 0)
		do_cheat(k_cheat_trolls);
	else if (string_insensitive_compare(text, k_text_nightmares) == 0)
		do_cheat(k_cheat_nightmares);
	else if (string_insensitive_compare(text, k_text_black_dragons) == 0)
		do_cheat(k_cheat_black_dragons);
	else if (string_insensitive_compare(text, k_text_sprites) == 0)
		do_cheat(k_cheat_sprites);
	else if (string_insensitive_compare(text, k_text_wolves) == 0)
		do_cheat(k_cheat_wolves);
	else if (string_insensitive_compare(text, k_text_elves) == 0)
		do_cheat(k_cheat_elves);
	else if (string_insensitive_compare(text, k_text_unicorn) == 0)
		do_cheat(k_cheat_unicorn);
	else if (string_insensitive_compare(text, k_text_phoenix) == 0)
		do_cheat(k_cheat_phoenix);
	else if (string_insensitive_compare(text, k_text_ogre_magi) == 0)
		do_cheat(k_cheat_ogre_magi);
	else if (string_insensitive_compare(text, k_text_behemoth) == 0)
		do_cheat(k_cheat_behemoth);
	else if (string_insensitive_compare(text, k_text_sea_monster) == 0)
		do_cheat(k_cheat_sea_monster);
	else if (string_insensitive_compare(text, k_text_shroud_fow) == 0)
		do_cheat(k_cheat_shroud_fow);
	else if (string_insensitive_compare(text, k_text_gain_skill) == 0)
		do_cheat(k_cheat_gain_skill);
	else if (string_insensitive_compare(text, k_text_increase_level) == 0)
		do_cheat(k_cheat_increase_level);
	else if (string_insensitive_compare(text, k_text_learn_spells) == 0)
		do_cheat(k_cheat_learn_spells);
	else if (string_insensitive_compare(text, k_text_lose_scenario) == 0)
		do_cheat(k_cheat_lose_scenario);
	else if (string_insensitive_compare(text, k_text_unlimited_movement) == 0)
		do_cheat(k_cheat_unlimited_movement);
	else if (string_insensitive_compare(text, k_text_win_scenario) == 0)
		do_cheat(k_cheat_win_scenario);
	else if (string_insensitive_compare(text, k_text_max_luck) == 0)
		do_cheat(k_cheat_max_luck);
	else if (string_insensitive_compare(text, k_text_max_morale) == 0)
		do_cheat(k_cheat_max_morale);
	else if (string_insensitive_compare(text, k_text_reveal_puzzle_map) == 0)
		do_cheat(k_cheat_reveal_puzzle_map);
	else if (string_insensitive_compare(text, k_text_tattooed_white_trash) == 0)
		do_cheat(k_cheat_tatooed_white_trash);
	else if (string_insensitive_compare(text, k_text_build_all_buildings) == 0)
		do_cheat(k_cheat_build_all_buildings);
	else if (string_insensitive_compare(text, k_text_access_cheat_menu) == 0)
		do_cheat(k_cheat_access_cheat_menu);
	if (string_insensitive_compare(text, k_text_old_man_jack) == 0)
		do_cheat(k_cheat_old_man_jack);
}

void t_dialog_cheat::do_cheat(int command)
{
	m_map->set_cheater(true);
	m_window->menu_click(command);
}
