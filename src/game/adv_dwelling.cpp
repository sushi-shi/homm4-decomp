#include "precompiled.h"

// Evidence: the header of the library stands in front of the own header. With the own header first
// t_adv_dwelling::read has three values at other places of its frame, and the exact link has to
// move seven parts of the object and not one.
#include <vector>

#include "adv_dwelling.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "combat_context_adv_object.h"
#include "creature.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "estimate_outcome.h"
#include "expansion_version.h"
#include "external_string.h"
#include "format_string.h"
#include "hero_keyword_replacer.h"
#include "installed_expansion.h"
#include "map_version.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "popup_window.h"
#include "random.h"
#include "recruit_dialog.h"
#include "replace_keywords.h"
#include "run_combat.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

#include <assert.h>

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

namespace
{
	int const          k_map_version = k_dwelling_map_version_with_events;
	int const          k_random_map_version = k_random_dwelling_map_version_with_events;
	int const          k_version_with_events = 3;
	int const          k_version_with_creature_array = 4; // before, one kind of creature
	int const          k_version_with_finer_population = 5;
	int const          k_version_with_creature_array_version = 6;
	int const          k_version = k_version_with_creature_array_version;
	int const          k_creature_level_count = 5;
	unsigned int const k_old_population_unit = 256; // of a creature

	// The names of the models, by the creatures that live there.
	DATA_AT(0x009740d0)
	char const* const k_model_names[k_creature_count] = {
		"Altar of Air",
		"Altar of Light",
		"Ballista Works",
		"Den of Thieves",
		"Behemoth Crag",
		"PillarOfEyes",
		"Dragon Cave",
		"Dragon Graveyard",
		"Centaur Stables",
		"Kennels",
		"Knight's Chapter",
		"Archery Range",
		"Barracks",
		"Cyclops Cave",
		"Spawning Pit",
		"Temple of the Damned",
		"Dragon Factory",
		"Dwarven Mines",
		"Altar of Earth",
		"Lava Tube",
		"Homestead",
		"Magic Forest",
		"Altar of Fire",
		"Parapet",
		"Altar of Wishes",
		"Barrow Mound",
		"Berserker Dwelling",
		"Golem Factory",
		"Griffin Cliffs",
		"Halfling Burrow",
		"Harpy Nest",
		"Hydra Pond",
		"Ice Cave",
		"Torture Chamber",
		"Faerie Mound",
		"Mage Tower",
		"Mantis Nest",
		"Statuary Garden",
		"",
		"Minotaur's Maze",
		"Monestary",
		"Cursed Pyramid",
		"Golden Pavilion",
		"Black Wood",
		"Nomad Tents",
		"Ogre Fort",
		"Orc Camp",
		"Hovel",
		"Funeral Pyre",
		"Guardhouse",
		"Pirates Cove",
		"Enchanted Grove",
		"",
		"Cemetery",
		"Squire's Guild",
		"Fae Trees",
		"Cliff Nest",
		"Cloud Castle",
		"Troglodyte Warren",
		"Troll Cave",
		"Unicorn Glade",
		"Mansion",
		"Altar of Water",
		"Tiger Den",
		"Wolf Den",
		"Crypt",
		"hot_house",
		"Goblin_Armory",
		"Ward_Sorcery",
		"Gargantuan_Dell",
		"Dark_Knights_Sanctum",
		"Siege_Workshop",
		"Beast_Pen",
		"",
	};

	DATA_AT(0x00a4cc28)
	static int g_guard_experience[k_creature_level_count - 1] = {0, 166, 750, 2000}; // by the level of the creatures

	DATA_AT(0x00a8eff0)
	t_register_with_type<t_adv_dwelling> g_dwelling_registration(k_adv_object_creature_dwelling);
	DATA_AT(0x00a8efec)
	t_object_registration<t_random_adv_dwelling> g_random_dwelling_registration(k_adv_object_random_creature_dwelling);

	VA(0x0043bf70, 0x108)
	std::string create_model_name(t_creature_type type)
	{
		assert(type < k_creature_count);
		if (*k_model_names[type] == '\0')
			return std::string();
		return std::string("creature generators.") + k_model_names[type];
	}

	// The addition that brought the dwelling of the creature. Those of the first
	// one came with the second.
	int get_dwelling_expansion(t_creature_type type)
	{
		int expansion = get_traits(type).expansion;

		return expansion == k_gathering_storm ? k_winds_of_war : expansion;
	}

	// Any creature of the level that has a dwelling.
	VA(0x0043c080, 0x141)
	t_creature_type pick_creature_type(int level)
	{
		assert(level > 0 && level <= k_creature_level_count);

		DATA_AT(0x00a8ef98)
		static std::vector<t_creature_type> creatures[k_creature_level_count];
		DATA_AT(0x00a8f000)
		static bool is_initialized = false;

		if (!is_initialized)
		{
			for (t_creature_type type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
			{
				if (create_model_name(type).empty())
					continue;
				if (type == k_creature_pirate)
					continue;

				if (get_dwelling_expansion(type) > get_installed_expansion())
					continue;

				int creature_level = get_traits(type).level;

				assert(creature_level > 0 && creature_level <= k_creature_level_count);
				creatures[creature_level - 1].push_back(type);
			}
			is_initialized = true;
		}

		std::vector<t_creature_type> const& choices = creatures[level - 1];

		assert(!choices.empty());
		return choices[random(choices.size())];
	}

	inline int to_base_class_map_format_version(int version)
	{
		return version;
	}

	inline int to_base_class_save_format_version(int version)
	{
		if (version == 0)
			return 0;
		if (version < k_version_with_events)
			return 1;
		return 2;
	}

	inline int random_to_base_class_map_format_version(int version)
	{
		if (version == 0)
			return 0;
		if (version < k_random_dwelling_map_version_with_events)
			return 1;
		return 2;
	}
}

VA(0x0043c1f0, 0x1fa)
t_adv_dwelling::t_adv_dwelling(t_creature_type type, t_player_color color)
	: t_owned_scriptable_adv_object(create_model_name(type))
{
	set_player_color(color);
	set_initial_values(type);
}

VA(0x0043c700, 0x2be)
t_adv_dwelling::t_adv_dwelling(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_owned_scriptable_adv_object(model_name)
{
	set_initial_values(static_cast<t_creature_type>(type.major_subtype()));
	if (get_installed_expansion() < k_winds_of_war
	    && get_traits(static_cast<t_creature_type>(type.major_subtype())).expansion > k_original_game)
	{
		ok_dialog(k_text_x2_required_error);
		throw t_adventure_map::t_read_failure_no_message();
	}
}

VA(0x0043c9c0, 0x114)
bool t_adv_dwelling::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (!t_owned_scriptable_adv_object::read_from_map(stream, handler, to_base_class_map_format_version(version)))
		return false;
	set_initial_values(get_creature_type());
	if (get_player_color() != k_player_gray)
		clear();
	return true;
}

int t_adv_dwelling::get_version() const
{
	return k_version;
}

VA(0x0043cae0, 0x26c)
bool t_adv_dwelling::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		return true;
	if (!t_owned_scriptable_adv_object::read(stream, type, to_base_class_save_format_version(version)))
		return false;
	if (version < 2)
	{
		set_initial_values(static_cast<t_creature_type>(type.major_subtype()));
		return true;
	}
	if (version < k_version_with_creature_array)
	{
		int creature_type = get<short>(stream); // only to get past it in the file
		int creature_count = get<int>(stream); // only to get past it in the file

		if (get_owner_number() < 0)
			set_initial_values(static_cast<t_creature_type>(type.major_subtype()));
	}
	else if (version < k_version_with_creature_array_version)
	{
		int army_version = get<signed char>(stream);

		t_creature_array::read_version(stream, army_version);
	}
	else
		t_creature_array::read(stream);
	m_fractional_population = get<int>(stream);
	if (version < k_version_with_finer_population)
		m_fractional_population = m_fractional_population * k_population_unit / k_old_population_unit;
	return true;
}

// Retail bug: who has visited the dwelling is not saved, as it is for the blacksmith, the mine and
// the creature bank. So after a saved game is loaded a right click tells nothing again.
VA(0x0043cd50, 0x5d)
bool t_adv_dwelling::write(std::streambuf& stream) const
{
	if (!t_owned_scriptable_adv_object::write(stream))
		return false;
	t_creature_array::write(stream);
	put<int>(stream, m_fractional_population);
	return true;
}

void t_adv_dwelling::set_initial_values(t_creature_type type)
{
	t_creature_traits const& traits = get_traits(type);
	int                      experience = g_guard_experience[traits.level - 1];

	clear();
	if (get_owner_number() < 0 && experience > 0)
		add(type, (experience + traits.experience / 2) / traits.experience);
	m_fractional_population = traits.growth * k_population_unit;
}

void t_adv_dwelling::grow(int population)
{
	m_fractional_population += population;
}

VA(0x0043cdb0, 0x47)
void t_adv_dwelling::process_new_day()
{
	if (get_owner_number() < 0)
		t_creature_array::process_new_day(true);
	else
	{
		int growth = get_traits(get_creature_type()).growth;

		grow(growth);
	}
}

namespace
{
	DATA_AT(0x00a8ef80)
	t_external_string const k_text_no_room("no_room.dwelling");
}

// Retail bug: in front of a guarded dwelling the sound of recruiting is played twice.
//
// Where this function returns without play_music, the music still comes back:
// t_adventure_map::post_trigger plays that of the ground after every visit.
VA(0x0043cf10, 0x987)
void t_adv_dwelling::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	t_player*                player = army->get_owner();
	std::string              text;
	t_creature_type          type = get_creature_type();
	t_creature_traits const& traits = get_traits(type); // Dead in retail (never read)
	int                      player_number = army->get_owner_number();

	if (player_number >= 0)
		m_visited[player_number] = true;

	t_sound_cache music = get_music_playing();

	if (army->is_local_human())
	{
		stop_music();
		get_dialog_sound(k_dialog_sound_recruit)->play(get_sound_volume());
	}

	if (is_ally(player, get_owner()))
	{
		if (army->is_local_human())
		{
			std::string message = replace_keywords(get_text("refused_ally"), "%name", get_name());

			ok_dialog(message, get_dialog_bottom(point), get_name());
			play_music(music);
		}
		return;
	}
	if (player_number != get_owner_number() && !empty())
	{
		t_hero_keyword_replacer         replacer;
		t_counted_ptr<t_combat_context> context;

		context = new t_combat_context_adv_object(army, this, point, NULL, NULL);
		if (player != NULL && !player->is_computer())
		{
			t_skill_mastery level = get_information_level();
			bool            approximate = level < k_mastery_advanced;

			replacer.add_creatures(*this, approximate);
			text = replacer(get_text("guarded"));
			if (level >= k_mastery_expert)
				text += "  " + get_outcome_text(*this);

			t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);

			dialog->set_text(text);
			dialog->add_creatures(*this, approximate);
			dialog->add_cancel_button();
			dialog->add_ok_button();
			dialog->set_default_result(t_basic_dialog::k_result_cancel);
			dialog->set_title(get_name());
			dialog->open(get_dialog_bottom(point));

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_recruit)->play(get_sound_volume());
			if (dialog->run_modal() == t_basic_dialog::k_result_cancel)
				return;
			play_music(music);
		}
		run_combat(*context, false, false);
		return;
	}
	visit(army, frame);
}

VA(0x0043d8a0, 0x32)
void t_adv_dwelling::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	frame->update_army(army);
	if (attacker_lost(result))
		return;
	visit(army, frame);
}

VA(0x0043d8e0, 0x600)
void t_adv_dwelling::visit(t_army* army, t_adventure_frame* frame)
{
	int       player_number = army->get_owner_number();
	t_player* player = army->get_owner();

	if (player_number != get_owner_number())
	{
		if (army->get_living_hero_count() == 0)
		{
			if (army->is_local_human())
				ok_dialog(get_text("no_heroes"));
			return;
		}
		set_owner(player_number);
	}

	t_creature_type          type = get_creature_type();
	t_creature_traits const& traits = get_traits(type);

	if (player == NULL)
		return;

	std::string text;

	if (m_fractional_population < k_population_unit)
	{
		if (player->is_computer())
			return;
		text = get_text("empty");
		text = replace_keywords(text, "%creature_name", traits.plural_name);
		ok_dialog(text, get_dialog_bottom(army->get_position()), get_name());
		return;
	}
	if (player->is_computer())
	{
		t_creature_purchaser purchaser(*this, *army);

		purchaser.go_shopping(*this, *army);
		return;
	}
	if (!army->get_creatures().can_add(type))
	{
		text = k_text_no_room;
		text = replace_keywords(k_text_no_room, "%creature_name", traits.plural_name);
		ok_dialog(text);
		return;
	}
	run_recruit_dialog(frame, frame, *army);
	frame->update();
}

VA(0x0043dee0, 0x200)
void t_adv_dwelling::run_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_array& army)
{
	t_creature_type          type = get_creature_type();
	t_creature_traits const& traits = get_traits(type);
	int                      count = m_fractional_population / k_population_unit;
	int                      cost = traits.cost[k_gold] * count;

	cost /= count;
	cost = (cost * (100 - army.get_recruitment_discount()) + 50) / 100;
	if (cost < 0)
		cost = 0;

	t_counted_ptr<t_recruit_dialog> dialog;
	t_player*                       player = get_owner();

	dialog = new t_recruit_dialog(parent, frame, type, count, player->get_funds(), cost);
	if (dialog->run_modal() == t_recruit_dialog::k_result_cancel)
		return;
	count = dialog->get_amount();
	if (count == 0)
		return;
	m_fractional_population -= count * k_population_unit;
	army.add(type, count);
	player->spend(dialog->get_total_cost());
}

VA(0x0043e0e0, 0xac0)
void t_adv_dwelling::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	int                           player_number = get_map()->get_local_player_number();
	std::string                   text;
	t_window*                     main_window = t_window::get_main_window();
	t_screen_point                point = event.screen_point;
	t_counted_ptr<t_basic_dialog> dialog;
	t_skill_mastery               level = get_information_level();
	t_creature_type               type = get_creature_type();

	if (!m_visited[player_number] && level > k_mastery_none)
		m_visited[player_number] = true;
	point = main_window->to_client(point);

	t_popup_window* popup = new t_popup_window(point, main_window);

	popup->set_cursor(frame->get_cursor(false));
	dialog = new t_basic_dialog(popup);
	if (!m_visited[player_number])
		text = get_text("help");
	else if (is_ally(get_owner(), &get_map()->get_local_player()))
		text = get_text("help_ally");
	else if (m_fractional_population < k_population_unit)
		text = get_text("help_empty");
	else if (get_owner_number() == player_number || empty())
		text = get_text("help_visited");
	else
	{
		int         count = 0;
		std::string guards;
		bool        approximate = level < k_mastery_advanced;

		text = get_text("help_guarded");
		dialog->add_creatures(*this, approximate);
		for (int i = 0; i < t_creature_array::k_size; i++)
			count += (*this)[i].get_number();
		if (approximate)
			guards = get_army_size_name(count, k_article_indefinite) + " " + get_creature_name(type, 2, false, false);
		else
			guards = format_string("%i", count) + " " + get_creature_name(type, count, false, false);
		text = replace_keywords(text, "%the_guards", guards);
		if (level >= k_mastery_expert)
		{
			text += "  ";
			text += get_outcome_text(*this);
		}
	}
	text = replace_keywords(text, m_fractional_population / k_population_unit, type, false);
	dialog->set_text(text);
	dialog->open(t_screen_point(0, 0), main_window->get_client_rect() - point, true, k_align_top, false);
	popup->fit_to_parent_rect();
}

VA(0x0043eba0, 0x67)
void t_adv_dwelling::set_owner(int player_number)
{
	if (get_owner() != NULL)
		get_owner()->remove(this);
	t_owned_scriptable_adv_object::set_owner(player_number);
	if (get_owner() != NULL)
		get_owner()->add(this);
}

VA(0x0043ec10, 0x4a)
void t_adv_dwelling::initialize(t_adventure_map& map)
{
	t_owned_scriptable_adv_object::initialize(map);
	if (get_owner_number() >= 0)
		get_owner()->add(this);
	if (m_map != NULL)
		m_map->cache_adventure_object_state(this);
}

VA(0x0043ec60, 0x19)
void t_adv_dwelling::update_state()
{
	t_owned_scriptable_adv_object::update_state();
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}

VA(0x0043ec80, 0x10)
void t_adv_dwelling::read_postplacement(t_adventure_map& map)
{
	t_creature_array::read_postplacement(map);
}

// Evidence: folded with t_creature_bank::on_event_record_start. The Mac version has it
// at this place (0x2f780).
void t_adv_dwelling::on_event_record_start()
{
	t_owned_scriptable_adv_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x0043ec90, 0x38)
void t_adv_dwelling::destroy()
{
	if (get_owner_number() >= 0)
		get_owner()->remove(this);
	t_owned_scriptable_adv_object::destroy();
}

VA(0x0043ecd0, 0x61)
bool t_adv_dwelling::preplacement(t_adventure_map& map, int pass)
{
	t_player* player = map.get_player(get_player_color());

	return t_creature_array::preplacement(map, pass, player);
}

VA(0x0043ed40, 0x44)
void t_adv_dwelling::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_owned_scriptable_adv_object::place(map, point);
	if (get_owner_number() >= 0)
		get_owner()->add(this);
}

// Retail bug: a week brings half of the growth in creatures, but `count` is that in the units of
// the population, 14 for a creature. So a dwelling that is not the player's own is worth what it
// gives in 14 weeks. A mine counts for three days.
VA(0x0043ed90, 0x288)
float t_adv_dwelling::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();

	if (player != get_owner())
	{
		float scale = ai.scale_for_aggression(player, get_owner());

		if (scale == 0.0f)
			return 0.0f;
		if (army.get_living_hero_count() == 0)
			return 0.0f;

		float value = 0.0f;

		if (!empty())
		{
			float loss = value_lost_in_combat(&army, this, true);
			float lost_value = army.ai_value() * loss;

			if (loss >= 0.95f)
				return 0.0f;
			value -= lost_value;
		}

		int        growth = get_traits(get_creature_type()).growth;
		int        count = growth * k_population_unit / 2;
		t_creature creature(get_creature_type(), count);
		float      result = (creature.ai_value() + value) * scale;

		return result;
	}
	else
	{
		float                value;
		t_creature_purchaser purchaser(*this, army);

		value = purchaser.query_shopping_value();

		if (army.ai_value() / 4.0f > value)
			return ai.moving_last_army() ? value * 0.05f : 0.0f;
		return value;
	}
}

VA(0x0043f100, 0x66)
float t_adv_dwelling::ai_activation_value_drop(t_creature_array const& army) const
{
	if (army.get_owner() == get_owner())
		return 0.0f;
	return value_lost_in_combat(&army, this, true);
}

VA(0x0043f170, 0x8)
t_skill_mastery t_adv_dwelling::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

VA(0x0043f180, 0x37)
bool t_adv_dwelling::is_triggered_by(t_creature_array const& army) const
{
	return !army.is_boat() || get_creature_type() == k_creature_pirate;
}

VA(0x0043f1c0, 0x182)
t_random_adv_dwelling::t_random_adv_dwelling(std::string const& model_name)
	: t_owned_scriptable_adv_object(model_name), m_creature_type(k_creature_peasant), m_linkage_data(true)
{
}

VA(0x0043f450, 0x9b)
bool t_random_adv_dwelling::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_random_map_version)
		return false;
	if (!t_owned_scriptable_adv_object::read_from_map(stream, handler, random_to_base_class_map_format_version(version)))
		return false;
	if (version >= k_random_dwelling_map_version_with_link)
	{
		if (!m_linkage_data.read_from_map(stream))
			return false;
	}
	else
		m_linkage_data.reset();
	return true;
}

// Retail bug: a dwelling that belongs to a player from the start has no guards, but a random one
// keeps them. They let the owner in and fight the other players.
VA(0x0043f4f0, 0xbc)
void t_random_adv_dwelling::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_adv_dwelling> dwelling = new t_adv_dwelling(m_creature_type, get_player_color());

	copy_events(*dwelling, *this);
	dwelling->place(map, point);
}

VA(0x0043f5b0, 0x9f)
bool t_random_adv_dwelling::preplacement(t_adventure_map& map, int pass)
{
	if (t_owned_scriptable_adv_object::preplacement(map, pass))
		return true;

	t_linkage_data::t_link_alignment alignment = m_linkage_data.get_link_alignment(map, pass);

	if (alignment == t_linkage_data::k_link_not_ready)
		return true;

	bool found = false;

	while (!found)
	{
		m_creature_type = pick_creature_type(get_creature_level());
		if ((alignment == t_linkage_data::k_link_random
		     || get_traits(m_creature_type).alignment == t_linkage_data::link_alignment_to_town_type(alignment))
		    && get_dwelling_expansion(m_creature_type) <= map.get_expansion_version())
			found = true;
	}
	return false;
}
