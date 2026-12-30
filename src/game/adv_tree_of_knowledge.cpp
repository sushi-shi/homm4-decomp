#include "precompiled.h"

#include "adv_tree_of_knowledge.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "dialog_tree_of_knowledge.h"
#include "external_string.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_gems_cost = 5;
	i32 const k_gold_cost = 2500;
	i32 const k_version = 1;

	t_object_registration<t_adv_tree_of_knowledge> registration(k_adv_object_tree_of_knowledge);
}

t_adv_tree_of_knowledge::t_adv_tree_of_knowledge(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

// Retail bug: an army without a hero reads that dead heroes are ineligible, for are_dead is true
// for it too. The table has a text "no_heroes" that nobody asks for.
void t_adv_tree_of_knowledge::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                               t_adventure_frame* frame)
{
	std::vector<t_hero*> heroes;
	bool                 has_buyer = false;
	bool                 has_learner = false;
	bool                 are_dead = true;
#if HOMM4_FIX_BUGS
	bool                 has_heroes = false;
#endif
	t_creature_array&    creatures = army->get_creatures();
	t_player*            player = army->get_owner();
	t_hero*              hero;
	i32                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = creatures[i].get_hero();
		if (hero == NULL)
			continue;
#if HOMM4_FIX_BUGS
		has_heroes = true;
#endif
		if (hero->is_dead())
			continue;
		are_dead = false;
		heroes.push_back(hero);
		if (!hero->can_add_experience(player))
			continue;
		has_learner = true;
		if (hero->has_visited(*this))
			continue;
		has_buyer = true;
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_experience)->play(get_sound_volume());

	std::string text;

	if (heroes.size() > 0 && !has_learner)
	{
		text = get_text("heroes_full");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	else if (are_dead == true)
	{
		text = get_text("heroes_dead");
		if (text == "")
			text = k_text_dead_heroes_ineligible;
#if HOMM4_FIX_BUGS
		if (!has_heroes)
			text = get_text("no_heroes");
#endif
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	else if (!has_buyer)
	{
		if (heroes.size() > 0)
		{
			text = get_text("Empty");
			ok_dialog(text, get_dialog_bottom(point));
		}
		else
		{
			text = get_text("Empty");
			ok_dialog(text, get_dialog_bottom(point));
		}
		play_music(music);
		return;
	}
	else
	{
		select_heroes_dialog(heroes, point, frame, army);
		play_music(music);
	}
}

void t_adv_tree_of_knowledge::select_heroes_dialog(std::vector<t_hero*> const& heroes, t_level_map_point_2d point,
                                                   t_adventure_frame* frame, t_army* army)
{
	t_counted_ptr<t_dialog_tree_of_knowledge> dialog;
	std::string                               text;

	if (m_cost_type == k_tree_of_knowledge_price_gold)
		text = replace_keywords(get_text("Initial"), k_gold_cost, k_gold);
	else
		text = replace_keywords(get_text("Initial"), k_gems_cost, k_gems);
	// Retail bug: the table has no text "help.rejected" (it has "help_visited" and "help.empty"),
	// so the help of a hero who cannot be chosen is empty.
	dialog = new t_dialog_tree_of_knowledge(frame);
	dialog->init_dialog(heroes, get_text("name"), text, get_text("help.rejected"), *this, army, m_cost_type);
	dialog->run_modal();

	std::vector<t_hero*> buyers;
	std::vector<i32>     experience;
	std::string          message;
	i32                  i;

	buyers = dialog->get_selected_heroes();
	if (buyers.size() == 0)
		return;
	else
		experience = dialog->get_gained_experience();

	t_basic_dialog* result_dialog = new t_basic_dialog(NULL);

	if (m_cost_type == k_tree_of_knowledge_price_gold)
		message = replace_keywords(get_text("Paid"), buyers.size() * k_gold_cost, k_gold);
	else
		message = replace_keywords(get_text("Paid"), buyers.size() * k_gems_cost, k_gems);
	result_dialog->set_text(message);
	for (i = 0; i < buyers.size(); i++)
		result_dialog->add_experience(experience[i], buyers[i]);
	result_dialog->add_ok_button();
	result_dialog->open(get_dialog_bottom(point));
	result_dialog->run_modal();
	for (i = 0; i < buyers.size(); i++)
		buyers[i]->check_level(*get_map(), frame, army->get_owner());
}

void t_adv_tree_of_knowledge::initialize(t_adventure_map& map)
{
	set_cost_type();
}

void t_adv_tree_of_knowledge::set_cost_type()
{
	m_cost_type = random(k_tree_of_knowledge_price_gold, k_tree_of_knowledge_price_gems);
}

i32 t_adv_tree_of_knowledge::get_version() const
{
	return k_version;
}

bool t_adv_tree_of_knowledge::read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version)
{
	if (version < 1)
	{
		set_cost_type();
		return true;
	}
	t_single_use_object::read(stream, type, version);
	m_cost_type = get<u8>(stream);
	return m_unused_flags.read(stream);
}

bool t_adv_tree_of_knowledge::write(std::streambuf& stream) const
{
	t_single_use_object::write(stream);
	put<u8>(stream, m_cost_type);
	return m_unused_flags.write(stream);
}

void t_adv_tree_of_knowledge::visit(t_hero* hero)
{
}
