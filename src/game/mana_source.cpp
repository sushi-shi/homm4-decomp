#include "precompiled.h"

#include "mana_source.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "creature_icon_window.h"
#include "elements_of.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"

namespace
{
	int const k_charge_rates[] = { 35, 50, 65, 80, 100 };

	DATA_AT(0x00abe5a4)
	t_object_registration<t_mana_source> const k_registration(k_adv_object_mana_recharger);
}

VA(0x00778c10, 0x111)
t_mana_source::t_mana_source(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

// Puts the portrait of the hero with the points above it into the dialog.
//
// Evidence: the debug build stores two constants in front of text_rect. Their names are ours.
static void show_bonus(t_hero* hero, int bonus, t_basic_dialog* dialog)
{
	t_screen_rect                rect;
	t_screen_point               point;
	t_window*                    window = new t_window(t_screen_rect(0, 0, 0, 0), t_window::k_invisible, dialog);
	t_cached_ptr<t_bitmap_group> bitmaps;
	std::string                  text;

	bitmaps = k_stat_icons_82.get();

	t_bitmap_group_window* icon = new t_bitmap_group_window(bitmaps, t_screen_point(0, 0), "spell_points", window);

	text = format_string("%+i %s", bonus, k_text_spell_points.c_str()); // Dead in retail (never read)
	point.x = icon->get_width() / 2;
	point.y = icon->get_height() + 5; // Dead in retail (never read)

	int const     k_gap = 5;
	int const     k_text_height = 18;
	t_screen_rect text_rect(0, icon->get_height() + k_gap, icon->get_width(), icon->get_height() + k_gap + k_text_height);

	text = format_string("+%i", bonus);

	t_text_window* label = new t_text_window(get_font(text_rect.height()), text_rect, window, text,
	                                         t_pixel_24(0, 0, 0));

	label->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	label->set_center_horizontal();
	point.y = text_rect.bottom + 5;
	rect = t_screen_rect(0, 0, k_small_portrait_size, k_small_portrait_size);

	t_creature_icon_window* portrait = new t_creature_icon_window(rect, window, hero, false);

	rect = portrait->get_client_rect();
	rect -= t_screen_point(rect.width() / 2, 0);
	rect += point;
	portrait->move(rect);
	window->set_size_from_children();
	dialog->add_display_window(window, hero->get_name(false));
}

// Retail bug: the help says that the spell points rise to this share of the maximum. They rise by
// it: a hero with half of his points has 85 percent of them after a Magic Well (35 percent).
VA(0x00778dc0, 0xc33)
void t_mana_source::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                     t_adventure_frame* frame)
{
	t_creature_array&    creatures = army->get_creatures();
	std::vector<t_hero*> heroes;
	int                  charge_rate = get_charge_rate();
	bool                 has_heroes = false;
	t_basic_dialog*      dialog = NULL;
	int                  i;

	if (!army->get_owner()->is_computer())
	{
		dialog = new t_basic_dialog(NULL);
		dialog->add_ok_button();
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (hero->is_dead())
			continue;

		int spell_points = hero->get_spell_points();
		int maximum = hero->get_maximum_spell_points();
		int level = hero->get_well_recharge_level();

		if (level >= charge_rate)
			continue;

		int bonus = maximum * (charge_rate - level) / 100;
		int new_spell_points = spell_points + bonus;

		if (new_spell_points > maximum)
		{
			new_spell_points = maximum;
			bonus = maximum - spell_points;
		}
		if (bonus <= 0)
			continue;
		hero->set_spell_points(new_spell_points);
		hero->set_well_recharge_level(level + bonus * 100 / maximum);
		heroes.push_back(hero);
		if (dialog != NULL)
			show_bonus(hero, bonus, dialog);
	}
	if (!army->get_owner()->is_computer())
	{
		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_mana)->play(get_sound_volume());
		if (!has_heroes)
		{
			ok_dialog(replace_text(get_text("no_heroes")), get_dialog_bottom(point));
			play_music(music);
			return;
		}
		if (heroes.size() == 0)
		{
			ok_dialog(replace_text(get_text("full")), get_dialog_bottom(point));
			play_music(music);
			return;
		}

		std::string text;
		std::string charge = format_string("%i%%", get_charge_rate());

		text = replace_keywords(get_text("initial"), heroes);
		text = replace_text(text);
		get_adventure_frame()->update();
		dialog->set_text(text);
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));
		dialog->run_modal();
		play_music(music);
	}
}

int t_mana_source::get_charge_rate() const
{
	int type = get_major_subtype();

	assert(type < ELEMENTS_OF(k_charge_rates));
	return k_charge_rates[type];
}

// Retail bug: a dead hero counts here, though it gets nothing.
//
// Evidence: two tests, one in the other. With && the compiler copies the function into its callers,
// and the original calls it.
VA(0x00779a00, 0x8a)
bool t_mana_source::benefits(t_army* army) const
{
	if (army == NULL)
		return false;

	int               charge_rate = get_charge_rate(); // Dead in retail (never read)
	t_creature_array& creatures = army->get_creatures();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;

		int spell_points = hero->get_spell_points();
		int maximum = hero->get_maximum_spell_points();
		int level = hero->get_well_recharge_level();

		if (spell_points < maximum)
			if (level < get_charge_rate())
				return true;
	}
	return false;
}

extern t_external_string const k_text_no_benefit("no_benefit.object");

VA(0x00779ba0, 0x187)
std::string t_mana_source::get_balloon_help() const
{
	t_adventure_frame* frame = get_adventure_frame();
	std::string        result = t_stationary_adventure_object::get_name();

	if (!benefits(frame->get_selected_army()))
		result += " " + k_text_no_benefit.get();
	return result;
}

VA(0x00779d30, 0x1e3)
std::string t_mana_source::replace_text(std::string const& text) const
{
	std::string percentage = format_string("%i%%", get_charge_rate());

	return replace_keywords(text, "%object_name", t_stationary_adventure_object::get_name(), "%percentage", percentage);
}

VA(0x00779f20, 0x225)
void t_mana_source::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text;

	if (!benefits(frame->get_selected_army()))
		text = get_text("help_visited");
	else
		text = get_text("help");
	text = replace_text(text);
	show_popup_text(text, event.screen_point);
}
