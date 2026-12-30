#include "precompiled.h"

#include <map>

#include "abstract_combat_ai_spell_action.h"
#include "adventure_map.h"
#include "ai_combat_data_cache.h"
#include "angle.h"
#include "area_effect_point.h"
#include "battlefield.h"
// Ours, not proven: the place of this line among the others.
#include "combat_ai.h"
#include "combat_ai_defend_action.h"
#include "combat_ai_melee_action.h"
#include "combat_ai_move_action.h"
#include "combat_ai_ranged_area_action.h"
#include "combat_ai_ranged_single_action.h"
#include "combat_ai_wait_action.h"
#include "combat_creature.h"
#include "combat_escape_data.h"
#include "combat_random_number_generator.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "combat_termination_listener.h"
#include "combat_window.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "main_window.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

namespace
{

// Waits until the player at the other computer of a network game has answered whether to retreat.
class t_suggest_retreat_done_listener : public t_network_message_processor, public t_combat_termination_listener
{
public:
	t_suggest_retreat_done_listener(t_battlefield& battlefield, t_combat_window* window);
	~t_suggest_retreat_done_listener();

	bool get_result() const // false if the combat goes on
	{
		return m_result;
	}
	void wait_for_answer()
	{
		while (!m_done)
		{
			::process_message();
			m_window->process_retreat_messages();
		}
	}
	virtual void on_combat_terminated();
	virtual bool process_message(t_counted_ptr<t_network_message> message);

private:
	bool                           m_result;
	t_battlefield&                 m_battlefield; // Never read
	t_counted_ptr<t_combat_window> m_window;
	bool                           m_done;
	u32                  m_player_id;
};

t_suggest_retreat_done_listener::t_suggest_retreat_done_listener(t_battlefield& battlefield, t_combat_window* window)
	: m_result(false), m_battlefield(battlefield), m_window(window), m_done(false),
	  m_player_id(window->get_remote_opponent_player_id())
{
	get_network_manager()->add_message_processor(this);
	window->add_termination_listener(this);
	if (window->declined_retreat())
	{
		m_done = true;
		window->clear_declined_retreat();
	}
	else if (battlefield.get_state() == k_combat_state_ended)
	{
		m_done = true;
		m_result = true;
	}
}

t_suggest_retreat_done_listener::~t_suggest_retreat_done_listener()
{
	get_network_manager()->remove_message_processor(this);
	m_window->remove_termination_listener(this);
}

// Retail bug: a player who leaves counts as the end of the combat. But the window lets the computer
// play on for that side. choose_action() then returns without an action, and nobody calls it again:
// the combat stands still.
bool t_suggest_retreat_done_listener::process_message(t_counted_ptr<t_network_message> message)
{
	switch (message->get_type())
	{
	case k_message_no_retreat:
		m_result = false;
		m_done = true;
		return true;

	case k_message_player_left:
		if (get<u32>(*message) == m_player_id)
		{
#if HOMM4_FIX_BUGS
			// Nobody is left to say yes, and the computer plays on for that side.
			m_result = false;
#else
			m_result = true;
#endif
			m_done = true;
		}
		return false;
	}
	return false;
}

void t_suggest_retreat_done_listener::on_combat_terminated()
{
	m_result = true;
	m_done = true;
}

} // namespace

// Retail bug: the random part is always 0. The test should find a weight that is not a number, but
// for such a comparison Visual C++ 6 looks only at the flag "equal", which the processor also sets
// when one of the two is not a number. So every weight counts as none, and the computer always does
// what it rates best, where up to 15 percent more should have made it less predictable.
void t_abstract_combat_ai_action::set_weight(double weight, i32 id_1, i32 id_2, t_combat_random_purpose purpose)
{
	m_weight = weight;
	if (weight == std::numeric_limits<double>::quiet_NaN())
		m_random_weight = 0.0;
	else
		m_random_weight = m_battlefield.get_random()(weight * 0.15, id_1, id_2, purpose);
}

t_abstract_combat_ai_spell_action::t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell,
                                                                     bool never_use, double weight)
	: t_abstract_combat_ai_action(battlefield, never_use, weight, spell->get_spell(), spell->get_caster()->get_battlefield_id(),
                               k_combat_random_ai_spell),
	  m_spell(spell), m_unknown_28(std::numeric_limits<double>::quiet_NaN())
{
}

t_abstract_combat_ai_spell_action::t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell,
                                                                     bool never_use, double weight, double unknown)
	: t_abstract_combat_ai_action(battlefield, never_use, weight, spell->get_spell(), spell->get_caster()->get_battlefield_id(),
                               k_combat_random_ai_spell),
	  m_spell(spell), m_unknown_28(unknown)
{
}

t_combat_ai::t_combat_ai(t_combat_creature& actor)
	: m_actor(actor)
{
}

// Offers the shots of a creature of the computer for a choice; none if it cannot shoot or is
// under Song of Peace. A plain shooter gets a shot at each living enemy in range that is not
// under Sanctuary and that Cowardice does not forbid. A shooter whose shot covers an area gets
// the places that hit an enemy, sorted by the range factor of the cells seen from where it
// stands (doubled if the view is obscured); of the places with one factor only those stay that
// no other beats by hitting all of their enemies and no friend more.
void t_combat_ai::generate_ranged()
{
	t_battlefield& battlefield = m_actor.get_battlefield();

	if (!battlefield.can_shoot(m_actor))
		return;
	if (m_actor.is_active(k_spell_song_of_peace))
		return;

	bool has_large_area = m_actor.has_ability(k_ability_large_area_effect);

	if (m_actor.has_ability(k_ability_area_effect) || has_large_area)
	{
		typedef std::map<i32, t_counted_ptr<t_area_effect_point> > t_range_map;

		t_area_effect_shape                     shape
			= has_large_area ? k_area_effect_shape_large_ranged_attack : k_area_effect_shape_ranged_attack;
		t_area_effect_point_set const&          base_set
			= battlefield.get_data_cache().get_base_area_effect_point_set(shape, is_hero_or_catapult(m_actor));
		t_area_effect_point_set                 best_set;
		t_area_effect_point_set::const_iterator base_iter;
		t_area_effect_point_set::iterator       best_iter;

		for (base_iter = base_set.begin(); base_iter != base_set.end(); base_iter++)
		{
			t_area_effect_point const&            base_point = **base_iter;
			t_combat_creature_set const&          creatures = base_point.get_affected_list();
			t_combat_creature_set::const_iterator creature_iter;
			bool                                  has_enemies = false;

			for (creature_iter = creatures.begin(); !has_enemies && creature_iter != creatures.end(); creature_iter++)
			{
				if ((*creature_iter)->belongs_to_defender() != m_actor.get_controller())
					has_enemies = true;
			}
			if (!has_enemies)
				continue;

			t_range_map                         points_by_range;
			t_map_point_2d_list const&          points = base_point.get_point_list();
			t_map_point_2d_list::const_iterator point_iter;

			for (point_iter = points.begin(); point_iter != points.end(); point_iter++)
			{
				t_map_point_2d const& point = *point_iter;
				t_ranged_result       result;

				if (battlefield.can_see_cell(m_actor, point, result))
				{
					i32 range_factor = m_actor.get_range_factor(point);

					if (result == k_ranged_result_obscured)
						range_factor *= 2;

					t_range_map::value_type                entry(range_factor, NULL);
					std::pair<t_range_map::iterator, bool> insertion(points_by_range.insert(entry));
					t_counted_ptr<t_area_effect_point>&    new_point = insertion.first->second;

					if (new_point == NULL)
					{
						new_point = new t_area_effect_point;
						new_point->set_range_factor(range_factor);
					}
					new_point->add_point(point);
				}
			}

			t_range_map::iterator range_iter(points_by_range.begin());

			for (; range_iter != points_by_range.end(); range_iter++)
			{
				t_counted_ptr<t_area_effect_point> new_point = range_iter->second;

				best_iter = best_set.begin();

				bool is_worse = false;

				while (!is_worse && best_iter != best_set.end())
				{
					t_area_effect_point const& best_point = **best_iter;

					if (best_point.get_range_factor() != new_point->get_range_factor())
					{
						best_iter++;
						continue;
					}
					if (area_effect_point_is_better(best_point, base_point))
					{
						is_worse = true;
						continue;
					}
					if (area_effect_point_is_better(base_point, best_point))
						best_iter = best_set.erase(best_iter);
					else
						best_iter++;
				}
				if (is_worse)
					continue;
				for (creature_iter = creatures.begin(); creature_iter != creatures.end(); creature_iter++)
					new_point->add_creature(*creature_iter);
				best_set.insert(new_point);
			}
		}
		for (best_iter = best_set.begin(); best_iter != best_set.end(); best_iter++)
		{
			t_counted_ptr<t_abstract_combat_ai_action> action(new t_combat_ai_ranged_area_action(battlefield, *best_iter));

			consider_action(action);
		}
	}
	else
	{
		t_combat_creature_list::iterator iter;

		for (iter = battlefield.creatures_begin(); iter != battlefield.creatures_end(); iter++)
		{
			t_counted_ptr<t_combat_creature> target = *iter;

			if (target->belongs_to_defender() == m_actor.get_controller())
				continue;
			if (target->get_number() == 0)
				continue;
			if (target->is_active(k_spell_sanctuary))
				continue;
			if (m_actor.check_cowardice(*target))
				continue;

			i32 range_factor = battlefield.get_range_factor(m_actor, *target);

			if (range_factor == 0)
				continue;

			t_counted_ptr<t_abstract_combat_ai_action> action(new t_combat_ai_ranged_single_action(battlefield, target, range_factor));

			consider_action(action);
		}
	}
}

void t_combat_ai::generate_spell()
{
	t_battlefield& battlefield = m_actor.get_battlefield();

	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!m_actor.can_cast(spell))
			continue;

		t_counted_ptr<t_combat_spell> combat_spell = create_combat_spell(battlefield, spell);

		if (combat_spell == NULL)
			continue;

		t_action_list actions;

		actions = combat_spell->generate_combat_ai_action_list(*this);
		if (!actions.empty())
			consider_action(get_best_of_list(actions));
	}
}

void t_combat_ai::consider_action(t_abstract_combat_ai_action* action)
{
	if (action == NULL)
		return;
	if (m_best_action == NULL || action->get_weight(*this) > m_best_action->get_weight(*this))
		m_best_action = action;
}

t_counted_ptr<t_abstract_combat_ai_action> t_combat_ai::get_best_of_list(t_action_list& list)
{
	t_counted_ptr<t_abstract_combat_ai_action> best = NULL;
	t_action_list::iterator                    iter;

	for (iter = list.begin(); iter != list.end(); iter++)
	{
		t_counted_ptr<t_abstract_combat_ai_action> action = *iter;

		if (!action->get_never_use(*this) && (best == NULL || action->get_weight(*this) > best->get_weight(*this)))
			best = action;
	}
	return best;
}

t_counted_ptr<t_abstract_combat_ai_action> t_combat_ai::get_best_action()
{
	m_best_action = NULL;
	m_best_action = generate_best_melee_action(*this);
	generate_ranged();
	generate_spell();
	generate_move_actions(*this);
	if (m_best_action != NULL)
		return m_best_action;

	t_battlefield& battlefield = m_actor.get_battlefield();

	if (!m_actor.is_waiting())
		return new t_combat_ai_wait_action(battlefield);
	return new t_combat_ai_defend_action(battlefield);
}

bool t_combat_ai::area_effect_point_is_better(t_area_effect_point const& left, t_area_effect_point const& right) const
{
	t_combat_creature_set::const_iterator left_iter = left.get_affected_list().begin();
	t_combat_creature_set::const_iterator left_end = left.get_affected_list().end();
	t_combat_creature_set::const_iterator right_iter = right.get_affected_list().begin();
	t_combat_creature_set::const_iterator right_end = right.get_affected_list().end();

	while (left_iter != left_end && right_iter != right_end)
	{
		if (*left_iter == *right_iter)
		{
			left_iter++;
			right_iter++;
		}
		else if (*left_iter < *right_iter)
		{
			if ((*left_iter)->belongs_to_defender() == m_actor.get_controller())
				return false;
			left_iter++;
		}
		else
		{
			if ((*right_iter)->belongs_to_defender() != m_actor.get_controller())
				return false;
			right_iter++;
		}
	}
	while (left_iter != left_end)
	{
		if ((*left_iter)->belongs_to_defender() == m_actor.get_controller())
			return false;
		left_iter++;
	}
	while (right_iter != right_end)
	{
		if ((*right_iter)->belongs_to_defender() != m_actor.get_controller())
			return false;
		right_iter++;
	}
	return true;
}

double t_combat_ai::would_interfere(t_combat_creature const& creature, t_combat_creature const& target, i32 angle,
                                    bool ignore_blindness)
{
	t_map_point_2d position = target.get_cell_position();
	t_map_point_2d center;

	if (target.is_in_tower())
		return 0.0;

	i32 half_size = target.get_half_footprint_size();

	center = position;
	center <<= k_subcell_shift;
	center.row += half_size;
	center.column += target.get_half_footprint_size();
	if (creature.is_friendly(target))
		return 0.0;
	if (!creature.is_alive() || creature.is_active(k_spell_frozen) || creature.is_active(k_spell_stun))
		return 0.0;
	if (!ignore_blindness && creature.is_active(k_spell_blind))
		return 0.0;

	i32 distance = creature.get_edge_subcell_distance(center);
	i32 maximum_distance = ((creature.get_attack_range() + 1) << k_subcell_shift) + half_size;

	if (distance > maximum_distance)
		return 0.0;

	i32 creature_angle = get_angle(creature.get_footprint_center(), center);

	return get_difference(creature_angle, angle) * 2 <= creature.get_arc_threat();
}

// What `remaining` starts with below.
static i32 const k_address_of_target_in_original = 0x01000000;

// Retail bug: nothing sets `remaining` to 0 before it adds up the hit points. It starts as the
// address of the target, a number in the millions, and next to that the hit points count for
// nothing. So the weight comes out near 0, and the computer sees hardly any gain in freeing its
// creatures from an enemy that interferes with them.
double t_combat_ai::get_zoc_change_weight(i32 damage, t_combat_creature const& target, bool is_melee, i32 angle)
{
	t_battlefield&                         battlefield = target.get_battlefield();
	double                                 weight = 0.0;
	i32                                    hits = target.get_total_hits();

	assert(hits > 0);

	t_combat_creature_list const&          creatures = battlefield.get_data_cache().get_creature_interferes_with_list(target);
	t_combat_creature_list::const_iterator iter;
	// Not set in the original, see above. The register held the address of the target there, another number in
	// every game. Here it is one number of that size, so that a combat goes the same way each time it is played.
	i32 remaining = k_address_of_target_in_original;

	for (iter = creatures.begin(); iter != creatures.end(); iter++)
	{
		t_combat_creature&                     creature = **iter;
		double                                 bonus = creature.get_interference_bonus();
		t_combat_creature_list const&          others = battlefield.get_data_cache().get_interferes_with_creature_list(creature);
		t_combat_creature_list::const_iterator other;

		for (other = others.begin(); other != others.end(); other++)
		{
			t_combat_creature const* other_creature = *other;

			if (other_creature != &target)
			{
				i32 other_hits = other_creature->get_total_hits();

				remaining += other_hits;
			}
		}

		i32 total = remaining + hits;

		if (damage < hits && (!is_melee || would_interfere(target, creature, angle, true) != 0.0))
			remaining += hits - damage;

		double ratio = static_cast<double>(remaining) / total;
		double value = (1.0 - ratio) * bonus;

		weight += value;
	}
	return weight;
}

// Whether the creature can hurt an enemy in this turn.
bool threatens_enemies(t_combat_creature const& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.can_shoot(creature))
		return true;
	if (creature.has_damage_spells())
		return true;

	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_ai_combat_data_cache&          cache = battlefield.get_data_cache();

	for (; iter != end; ++iter)
	{
		t_combat_creature* other = *iter;

		if (other->get_number() == 0)
			continue;
		if (creature.get_controller() == other->get_controller())
			continue;

		t_attack_angle_list const& angles = cache.get_attack_angles(creature, *other, false);

		if (angles.empty())
			continue;
		if (angles.get_closest()->path_cost <= creature.get_combat_movement())
			return true;
	}
	return false;
}

static t_external_string const k_text_suggest_surrender("suggest_surrender.misc");
static t_external_string const k_text_suggest_retreat_instead("suggest_retreat_instead.misc");
static t_external_string const k_text_suggest_retreat_after_refusal("suggest_retreat_after_refusal.misc");
static t_external_string const k_text_suggest_retreat("suggest_retreat.misc");
static t_external_string const k_text_request_surrender("request_surrender.misc");
static t_external_string const k_forced_surrender("forced_surrender.combat");

// Asks the player of the other side whether the computer player may surrender.
bool request_surrender(t_battlefield& battlefield, bool defender, bool& was_forced)
{
	std::string             cost = format_string("%i", battlefield.calculate_surrender_cost(defender));
	std::string             text;
	t_hero_keyword_replacer replacer;
	t_skill                 skill;
	t_hero const*           hero;

	replacer.add_keyword("%surrender_cost", cost);
	replacer.add_keyword("%town_name", battlefield.get_escape_data().town_names[defender + k_town_for_surrender]);
	was_forced = battlefield.can_force_surrender(defender, hero, skill);
	if (was_forced)
	{
		replacer.add_hero(hero);
		replacer.add_skill(skill);
		text = replacer(k_forced_surrender);
		ok_dialog(text);
		return true;
	}
	text = replacer(k_text_request_surrender);
	return yes_no_dialog(text, true);
}

// Ours, not proven: the L behind 50.
static bool should_retreat(t_battlefield& battlefield, bool defender)
{
	t_player* player = battlefield.get_player(defender);

	if (player == NULL)
		return false;
	if (player->is_computer())
	{
		t_combat_window*        window = battlefield.get_combat_window();
		t_combat_context const& context = *window->get_context();
		t_adventure_map*        map = context.get_adventure_map();

		switch (map->get_player_difficulty())
		{
		case k_difficulty_novice:
			return false;

		case k_difficulty_intermediate:
			if (battlefield.get_random()(100, k_no_battlefield_id, defender, k_combat_random_ai_retreat) >= 50)
				return false;
			break;
		}
	}

	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	bool                    all_die = true;
	bool                    hurts_enemy = false;
	bool                    has_losses = false;

	if (cache.get_total_combat_value(defender) * 2 > cache.get_total_combat_value(!defender))
		return false;

	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature* creature = *iter;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == defender)
		{
			if (cache.get_approximate_lifespan(*creature) > 1)
				all_die = false;

			i32 time = cache.get_approximate_first_casualty_time(*creature);

			if (creature == battlefield.get_acting_creature())
				time--;
			if (time < 2)
				has_losses = true;
		}
		else if (cache.get_approximate_losses(*creature) > 0)
			hurts_enemy = true;
	}
	if (has_losses)
		return all_die || !hurts_enemy;
	return false;
}

// Never called: whether a side has lost the last hero that it brought along.
static bool no_heroes(t_battlefield& battlefield, bool defender)
{
	t_combat_creature_list::iterator iter = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iter != end; ++iter)
	{
		t_combat_creature const& creature = **iter;

		if (creature.belongs_to_defender() != defender || creature.is_summoned())
			continue;
		if (creature.get_hero() != NULL)
			return false;
	}
	return true;
}

static bool suggest_retreat(t_battlefield& battlefield, bool defender)
{
	t_combat_window*            window = battlefield.get_combat_window();
	std::string                 text;
	t_combat_escape_data const& data = battlefield.get_escape_data();

	if (battlefield.can_surrender(defender, NULL))
	{
		std::string cost = format_string("%i", battlefield.calculate_surrender_cost(defender));

		text = replace_keywords(k_text_suggest_surrender, "%surrender_cost", cost, "%town_name",
                          data.town_names[defender + k_town_for_surrender]);
		if (yes_no_dialog(text, true))
		{
			if (!window->is_networked_combat() || window->net_request_surrender())
			{
				battlefield.surrender();
				return true;
			}
			text = k_text_suggest_retreat_after_refusal;
		}
		else
			text = k_text_suggest_retreat_instead;
	}
	else
		text = k_text_suggest_retreat;
	if (!battlefield.can_retreat(defender, NULL))
		return false;
	text = replace_keywords(text, "%town_name", data.town_names[defender + k_town_for_retreat]);
	if (!yes_no_dialog(text, true))
		return false;
	if (window->is_networked_combat())
		window->net_send_retreat();
	if (defender)
		window->force_combat_termination(k_combat_result_defender_retreated);
	else
		window->force_combat_termination(k_combat_result_attacker_retreated);
	return true;
}

bool ai_check_retreat(t_battlefield& battlefield)
{
	bool defender = battlefield.get_acting_side();

	if (battlefield.get_retreat_checked(defender))
		return false;
	if (!should_retreat(battlefield, defender))
		return false;
	battlefield.set_retreat_checked(defender, true);

	t_player*                      player = battlefield.get_player(defender);
	t_counted_ptr<t_combat_window> window = battlefield.get_combat_window();

	if (!player->is_computer())
	{
		// Retail bug: once the other player has left the game, is_local() is true for that side
		// too. The one who stayed is asked whether the enemy shall retreat, and "yes" lets it go.
		if (window->is_local(defender))
		{
			bool result = suggest_retreat(battlefield, defender);

			if (!result)
			{
				if (window->is_networked_combat())
				{
					t_counted_ptr<t_network_message> message = new t_network_message(k_message_no_retreat);

					get_network_manager()->send(window->get_remote_opponent_player_id(), message);
				}
			}
			return result;
		}
		else
		{
			t_suggest_retreat_done_listener listener(battlefield, window);

			listener.wait_for_answer();
			return listener.get_result();
		}
	}
	bool was_forced;

	if (battlefield.can_surrender(defender, NULL))
	{
		if (request_surrender(battlefield, defender, was_forced))
		{
			battlefield.surrender();
			return true;
		}
	}
	if (!battlefield.can_retreat(defender, NULL))
		return false;
	if (defender)
		window->force_combat_termination(k_combat_result_defender_retreated);
	else
		window->force_combat_termination(k_combat_result_attacker_retreated);
	return true;
}

