#include "precompiled.h"

#include "fireball.h"

#include <math.h>
#include <vector>

#include "abstract_combat_ai_spell_action.h"
#include "battlefield.h"
#include "can_cast.h"
#include "cloud_animation.h"
#include "combat_actor_model_cache.h"
#include "combat_spell_registration.h"
#include "counted_animation.h"
#include "external_string.h"
#include "handler.h"
#include "magic_mirror.h"
#include "map_rect_2d.h"
#include "mass_spell.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "spell_properties.h"

extern t_external_string const k_text_cannot_see_cell; // stands in can_cast

namespace
{
t_combat_spell_registration<t_fireball> const k_fireball_registration(k_spell_fireball);
t_combat_spell_registration<t_fireball> const k_kreegan_fire_registration(k_spell_kreegan_fire);
}

t_area_spell::t_area_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
{
}

VA(0x007162b0, 0xd)
void t_area_spell::ai_cast_spell()
{
	m_battlefield.begin_spell(m_target);
}

VA(0x007162c0, 0x14f)
bool t_area_spell::begin_casting()
{
	std::string reason;

	if (!check_song_of_peace(*m_caster, m_spell, &reason))
	{
		ok_dialog(reason);
		return false;
	}
	return true;
}

VA(0x00716410, 0x10b)
void t_area_spell::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	net_send_spell(targets);
}

// Evidence: the Mac version has it at this place (0x347010).
void t_area_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	m_target = *targets.front().get_position();
	m_battlefield.begin_spell(m_target);
}

// Whether every creature of the side that stands on the second list stands on the first one too.
// Both lists have the order of the battlefield.
VA(0x00716770, 0x6f)
static bool contains(t_ai_area_target const& left, t_ai_area_target const& right, bool defender)
{
	t_combat_creature_list::const_iterator left_iterator = left.creatures.begin();
	t_combat_creature_list::const_iterator left_end = left.creatures.end();
	t_combat_creature_list::const_iterator right_iterator = right.creatures.begin();
	t_combat_creature_list::const_iterator right_end = right.creatures.end();

	while (right_iterator != right_end && (*right_iterator)->belongs_to_defender() != defender)
		++right_iterator;
	while (right_iterator != right_end)
	{
		while (left_iterator != left_end && *left_iterator != *right_iterator)
			++left_iterator;
		if (left_iterator == left_end)
			return false;
		++left_iterator;
		do
			++right_iterator;
		while (right_iterator != right_end && (*right_iterator)->belongs_to_defender() != defender);
	}
	return true;
}

// Whether a caster of this side hits all the enemies with the first target that it hits with the
// second one, and either more of them or no friend that the second one spares.
static bool is_better(t_ai_area_target const& left, t_ai_area_target const& right, bool defender)
{
	if (!contains(left, right, !defender))
		return false;
	if (!contains(right, left, !defender))
		return true;
	return contains(right, left, defender);
}

// Keeps only the targets that no other one beats.
static void insert_target(t_ai_area_target_list& targets, t_ai_area_target const& target, bool defender)
{
	t_ai_area_target_list::iterator iterator = targets.begin();
	t_ai_area_target_list::iterator old;

	while (iterator != targets.end())
	{
		if (is_better(*iterator, target, defender))
			return;
		if (is_better(target, *iterator, defender))
		{
			old = iterator;
			++iterator;
			targets.erase(old);
		}
		else
			++iterator;
	}
	targets.push_back(target);
}

VA(0x00716520, 0x24f)
void t_area_spell::evaluate_target(t_map_point_2d const& position, t_ai_area_target_list& targets) const
{
	if (!m_battlefield.can_see_cell(*m_caster, position))
		return;

	t_ai_area_target target;

	target.creatures = get_targets(m_caster, position);
	if (target.creatures.empty())
		return;

	t_combat_creature_list::iterator iterator = target.creatures.begin();
	t_combat_creature_list::iterator end = target.creatures.end(); // Dead in retail (never read)

	target.value = 0.0;
	for (; iterator != target.creatures.end(); iterator++)
		target.value += ai_weight(**iterator);
	if (target.value <= 0.0)
		return;
	target.position = position;
	insert_target(targets, target, m_caster->get_controller());
}

// The cells from which the spell reaches the creature: a square around it in parts of a cell,
// widened to whole cells.
VA(0x007168f0, 0x78)
static t_map_rect_2d get_target_extent(t_combat_creature const& creature, int radius)
{
	t_map_rect_2d  extent;
	t_map_point_2d center;
	int            reach = radius + creature.get_half_footprint_size();

	center = creature.get_footprint_center();

	extent.top_left = center;
	extent.bottom_right = center;
	extent.top_left.column -= reach;
	extent.top_left.row -= reach;
	extent.bottom_right.column += reach;
	extent.bottom_right.row += reach;
	extent.top_left.column >>= k_subcell_shift;
	extent.top_left.row >>= k_subcell_shift;
	extent.bottom_right.column = (extent.bottom_right.column + 15) >> k_subcell_shift;
	extent.bottom_right.row = (extent.bottom_right.row + 15) >> k_subcell_shift;
	return extent;
}

// Looks at all cells from which the spell reaches both creatures.
VA(0x007167e0, 0x109)
void t_area_spell::evaluate_overlap(t_combat_creature const& first, t_combat_creature const& second,
                                    t_ai_area_target_list& targets) const
{
	t_map_rect_2d extent;
	t_map_rect_2d second_extent;
	int           radius = get_radius();

	extent = get_target_extent(first, radius);
	second_extent = get_target_extent(second, radius);
	extent = intersection(extent, second_extent);

	if (extent.height() <= 0 || extent.width() <= 0)
		return;

	t_battlefield& battlefield = m_battlefield;
	t_map_point_2d position;

	for (position.row = extent.top(); position.row < extent.bottom(); position.row++)
	{
		for (position.column = extent.left(); position.column < extent.right(); position.column++)
		{
			if (!battlefield.is_valid(position))
				continue;
			evaluate_target(position, targets);
		}
	}
}

// Looks for each enemy at the place where the caster hits it, and for each two of them at the cells
// that reach both.
VA(0x00716970, 0x1f3)
void t_area_spell::evaluate_targets(t_ai_area_target_list& targets) const
{
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator other;
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == m_caster->get_controller())
			continue;
		if (battlefield.can_see(*m_caster, *creature))
		{
			t_map_point_2d position;

			position = creature->get_footprint_center() >> k_subcell_shift;

			position = creature->get_impact_point(get_cell(m_caster->get_footprint_center()), position);
			evaluate_target(position, targets);
		}

		other = iterator;
		for (++other; other != end; ++other)
		{
			t_combat_creature* other_creature = *other;

			if (other_creature->get_number() == 0)
				continue;
			if (other_creature->belongs_to_defender() == m_caster->get_controller())
				continue;
			evaluate_overlap(*creature, *other_creature, targets);
		}
	}
}

VA(0x00716b70, 0x3ae)
t_combat_spell::t_action_list t_area_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list                   list;
	t_ai_area_target_list           targets;
	t_ai_area_target_list::iterator iterator;
	t_ai_area_target*               best = NULL;

	if (m_caster->is_active(k_spell_song_of_peace))
		return list;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return list;
	evaluate_targets(targets);
	if (targets.empty())
		return list;
	for (iterator = targets.begin(); iterator != targets.end(); ++iterator)
	{
		if (best == NULL || iterator->value > best->value)
		{
			best = &*iterator;
			m_target = best->position;
		}
	}
	list.push_back(new t_combat_ai_spell_action(m_battlefield, this, best->value));
	return list;
}

// The walls of a castle protect who stands behind them, if the spell strikes outside.
VA(0x00717030, 0x24c)
t_combat_creature_list t_area_spell::get_targets(t_counted_ptr<t_combat_creature> caster, t_map_point_2d const& position) const
{
	t_combat_creature_list           list;
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	t_map_point_2d                   center = get_cell_center(position);
	int                              radius = get_radius();

	for (; iterator != end; iterator++)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_number() <= 0)
			continue;
		if (creature->get_edge_subcell_distance(center) >= radius)
			continue;
		if (!can_affect(*caster, m_spell, *creature))
			continue;
		if (m_battlefield.is_in_castle(creature->get_cell_position()) && !m_battlefield.is_in_castle(position))
			continue;
		list.push_back(creature);
	}
	return list;
}

VA(0x00717280, 0x17e)
bool t_area_spell::can_cast(t_map_point_2d const& position) const
{
	t_combat_creature_list targets;

	if (!m_battlefield.can_see_cell(*m_caster, position))
		return false;

	targets = get_targets(m_caster, position);

	t_combat_creature_list::iterator iterator = targets.begin();
	t_combat_creature_list::iterator list_end = targets.end(); // Dead in retail (never read)

	for (; iterator != targets.end(); iterator++)
	{
		if (!m_caster->is_friendly(**iterator))
			return true;
	}
	return false;
}

VA(0x00717400, 0x70)
bool t_area_spell::can_cast(t_screen_point const& point) const
{
	t_map_point_2d position;

	if (!get_map_point(point, position))
		return false;
	return can_cast(position);
}

// Retail bug: nothing asks whose creature it is. So one with Magic Mirror throws the spell of its
// own hero back at the hero. The spells with a single target ask
// (t_combat_spell_single_target::cast_and_mirror).
VA(0x00717470, 0x211)
void t_area_spell::execute(t_combat_creature& target)
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator iterator;
	t_combat_creature_list::iterator list_end;

	targets = get_targets(m_caster, m_target);

	int power = m_caster->get_spell_power(m_spell);

	iterator = targets.begin();
	list_end = targets.end(); // Dead in retail (never read)
	pay_cost();
	for (; iterator != targets.end(); iterator++)
	{
		if ((*iterator)->has_magic_mirror())
			m_battlefield.add_action(new t_mirror_spell_action(*iterator, this, power), false);
	}
	if (!m_is_from_artifact)
		m_caster->set_default_spell(m_spell);
	cast(m_caster, m_target, m_caster->get_spell_power(m_spell), false);
}

VA(0x00717690, 0x3d9)
void t_area_spell::launch(t_missile_type type, t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power,
                          bool mirrored)
{
	t_map_point_3d                                                end;
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                start;
	t_map_point_2d                                                cell;
	t_combat_creature_list                                        targets;
	t_combat_creature_list::iterator                              iterator;
	t_combat_creature_list::iterator                              list_end;
	t_ranged_result                                               result;
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	start = caster->get_missile_offset();
	cell = start >> k_subcell_shift;

	t_combat_creature* creature = m_battlefield.get_ranged_target(*caster, get_cell_center(position), result, false, NULL);

	if (creature != NULL)
		position = creature->get_impact_point(cell, position);
	targets = get_targets(caster, position);
	iterator = targets.begin();
	list_end = targets.end(); // Dead in retail (never read)
	for (; iterator != targets.end(); iterator++)
		m_battlefield.preload_flinch(**iterator);
	end.row = position.row;
	end.column = position.column;
	end <<= k_subcell_shift;
	end += k_half_battlefield_cell;
	end.height = m_battlefield.compute_terrain_height(end);

	t_impact_data data;

	data.power = power;
	data.mirrored = mirrored;
	handler = add_3rd_argument(bound_handler(*this, &t_area_spell::impact), data);
	m_battlefield.launch_missile(type, *caster, start, end, handler, message);
}

VA(0x00717a70, 0xca)
void t_area_spell::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power)
{
	t_map_point_2d position;

	position = get_cell(m_caster->get_footprint_center());
	m_battlefield.set_spell(this);
	cast(target, position, power, true);
}

// Dead in retail (never called).
double t_area_spell::get_square_value(t_map_point_2d const& position) const
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator iterator;
	double                           value = 0.0;

	targets = get_targets(m_caster, position);
	for (iterator = targets.begin(); iterator != targets.end(); ++iterator)
		value += ai_weight(**iterator);
	return value;
}

bool t_area_spell::get_map_point(t_screen_point const& point, t_map_point_2d& position) const
{
	if (!m_battlefield.cell_hit_test(point, position))
		return false;

	t_combat_creature* creature = m_battlefield.creature_hit_test(point);

	return m_battlefield.get_area_range_target(creature, position, get_radius());
}

VA(0x00717b40, 0x28a)
t_mouse_window* t_area_spell::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_combat_creature_list targets;
	t_map_point_2d         position;
	t_mouse_window*        cursor = m_battlefield.get_blocked_cursor();

	if (!get_map_point(point, position))
	{
		help_text = replace_spell_keywords(k_text_cannot_see_cell, *m_caster, m_spell, NULL);
		return cursor;
	}

	t_combat_creature* creature = m_battlefield.get_creature(position);

	if (!check_line_of_sight(*m_caster, m_spell, position, &help_text))
	{
		m_battlefield.select_target(creature);
		return cursor;
	}
	targets = get_targets(m_caster, position);
	if (contains_enemies(*m_caster, m_spell, targets, &help_text))
	{
		m_battlefield.select_targets(targets);
		return m_battlefield.get_spell_cursor();
	}
	m_battlefield.select_target(creature);
	if (creature != NULL)
		::can_cast(*m_caster, m_spell, *creature, &help_text);
	return cursor;
}

VA(0x00717dd0, 0x99)
bool t_area_spell::left_click(t_screen_point const& point)
{
	t_map_point_2d position;

	if (!get_map_point(point, position))
		return false;
	if (!can_cast(position))
		return false;
	m_target = position;
	m_battlefield.begin_spell(position);
	return true;
}

VA(0x00717e70, 0x300)
void t_area_spell::place_spell(t_cached_ptr<t_combat_actor_model> model, t_map_point_2d position, bool mirrored)
{
	t_counted_ptr<t_combat_actor> actor;
	t_combat_action_message       message(*m_caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	actor = new t_unsaved_combat_actor(&m_battlefield, model, k_combat_actor_action_prewalk, k_direction_northeast);
	if (!actor->has_action(k_combat_actor_action_prewalk, k_direction_northeast))
		actor->set_current_action(k_combat_actor_action_walk);

	int half_size = actor->get_half_footprint_size();

	position.row -= half_size;
	position.column -= half_size;
	if (m_battlefield.off_map(*actor, get_cell(position)))
		return;
	m_battlefield.place_object(actor, position);

	t_cloud_animation* animation = new t_cloud_animation(m_battlefield, *actor);

	animation->display_action_message(message);
	actor->set_animation(animation);
}

VA(0x00718170, 0x1aa)
void t_area_spell::impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, t_impact_data data)
{
	t_combat_creature_list targets;
	t_map_point_2d         cell = position >> k_subcell_shift;

	targets = get_targets(attacker, cell);

	t_combat_creature_list::iterator iterator = targets.begin();
	t_combat_creature_list::iterator list_end = targets.end(); // Dead in retail (never read)

	play_sound();
	for (; iterator != targets.end(); iterator++)
		cast_on(attacker, *iterator, data.power, data.mirrored);
	show_impact(position, data.mirrored);
	m_battlefield.set_spell(NULL);
}

VA(0x00718320, 0x6)
int t_area_spell::get_radius() const
{
	return 0x40; // 4 cells
}

t_fireball::t_fireball(t_battlefield& battlefield, t_spell spell) : t_area_spell(battlefield, spell)
{
}

VA(0x007183e0, 0x166)
bool t_fireball::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	int                     damage = target->modify_spell_damage(caster, power, m_spell);
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	target->add_damage(damage, caster, false, false, message);
	target->check_flinch(message);
	target->apply_damage(m_battlefield, true);
	return true;
}

VA(0x00718550, 0xa0)
void t_fireball::cast(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power, bool mirrored)
{
	t_missile_type type;

	if (is_potion())
		type = k_missile_potion;
	else
		type = k_missile_fireball;
	launch(type, caster, position, power, mirrored);
}

VA(0x007185f0, 0x3e)
double t_fireball::ai_weight(t_combat_creature const& target) const
{
	if (!can_affect(*m_caster, m_spell, target))
		return 0.0;
	return get_damage_spell_weight(*m_caster, target, m_spell);
}

double t_fireball::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x00718630, 0x140)
void t_fireball::place_fireball(t_map_point_2d position, bool mirrored)
{
	static t_combat_actor_model_cache_set cache("spells.fireball");

	place_spell(cache.get(m_battlefield.get_model_scale()), position, mirrored);
}

VA(0x00718780, 0x17)
void t_fireball::show_impact(t_map_point_2d position, bool mirrored)
{
	place_fireball(position, mirrored);
}

namespace
{
class t_inferno : public t_fireball
{
public:
	t_inferno(t_battlefield& battlefield, t_spell spell);

protected:
	virtual int  get_radius() const;
	virtual void show_impact(t_map_point_2d position, bool mirrored);
}; // SIZE(t_inferno, 0x40)

t_combat_spell_registration<t_inferno> const k_inferno_registration(k_spell_inferno);

t_inferno::t_inferno(t_battlefield& battlefield, t_spell spell) : t_fireball(battlefield, spell)
{
}

VA(0x00718870, 0x6)
int t_inferno::get_radius() const
{
	return 0x70; // 7 cells
}

// A fireball in the middle and one on each of the four sides.
//
// Their middles in cells, by rows and columns; north is up on the screen. A fireball reaches 4
// cells, so along the rows and along the columns the five end at the radius of the spell, 7 cells
// from the target. Up, down, left and right they go on to 8.2 cells, where it hurts nobody:
//
//     column     -3        0       +3
//     row -3    north             east
//          0             target
//         +3    west              south
VA(0x00718880, 0x80)
void t_inferno::show_impact(t_map_point_2d position, bool mirrored)
{
	int            distance = get_radius() - t_fireball::get_radius();
	t_map_point_2d target;

	place_fireball(position, mirrored);

	t_direction direction = k_direction_north;

	for (int i = 0; i < 4; i++)
	{
		target = position + get_direction_offset(direction) * distance;
		place_fireball(target, mirrored);
		direction = clockwise(direction, 2);
	}
}

class t_armageddon;

// Throws the missiles of an armageddon, one after the other.
class t_fireball_releaser : public t_idle_processor, public t_counted_animation
{
public:
	t_fireball_releaser(t_battlefield& battlefield);

	virtual void on_idle();

	void add(t_map_point_2d const& target);
	void set(t_armageddon* spell);
	void start();

protected:
	// Where a missile that comes from this side of the target enters the map.
	t_map_point_3d compute_origin(t_map_point_3d const& target, t_map_point_3d const& offset) const;

	t_armageddon*               m_spell;
	std::vector<t_map_point_2d> m_targets;
};

class t_armageddon : public t_fireball
{
public:
	t_armageddon(t_battlefield& battlefield, t_spell spell);

	virtual void          ai_cast_spell();
	virtual bool          begin_casting();
	virtual void          begin_remote_casting(t_combat_target_list const& targets);
	virtual void          execute(t_combat_creature& target);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual void          initiate_remote_casting();

	void impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, bool mirrored);

protected:
	t_fireball_releaser m_releaser;
}; // SIZE(t_armageddon, 0x9c)

t_combat_spell_registration<t_armageddon> const k_armageddon_registration(k_spell_armageddon);

t_armageddon::t_armageddon(t_battlefield& battlefield, t_spell spell) : t_fireball(battlefield, spell), m_releaser(battlefield)
{
	m_releaser.set(this);
}

VA(0x00718a10, 0xb)
void t_armageddon::ai_cast_spell()
{
	m_battlefield.begin_spell(NULL);
}

VA(0x00718a20, 0x276)
bool t_armageddon::begin_casting()
{
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	t_counted_ptr<t_combat_creature> target; // Dead in retail (never used): the game constructs and destroys it
	std::string                      reason; // Dead in retail (never used): the same

	for (; iterator != end; iterator++)
	{
		if (can_affect(*m_caster, m_spell, **iterator))
			break;
	}
	if (iterator == end)
	{
		std::string text;

		text = replace_keywords(k_text_no_effect, "%spell_name", get_spell_name(m_spell));
		ok_dialog(text);
		return false;
	}
	m_battlefield.begin_spell(NULL);
	return true;
}

void t_armageddon::begin_remote_casting(t_combat_target_list const& targets)
{
	m_battlefield.begin_spell(NULL);
}

VA(0x00718ca0, 0xb2)
void t_armageddon::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

// Retail bug: pay_cost() is missing, which every other spell calls here. So Armageddon costs no
// spell points.
VA(0x00718d60, 0x162)
void t_armageddon::execute(t_combat_creature& target)
{
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	t_map_point_2d                   position;
	t_combat_action_message          message(target, get_action_text(false), k_combat_action_message_priority_normal);

	m_releaser.display_action_message(message);
	for (; iterator != end; iterator++)
	{
		if (can_affect(*m_caster, m_spell, **iterator))
		{
			position = get_cell((*iterator)->get_footprint_center());
			m_releaser.add(position);
		}
	}
	play_sound();
	m_releaser.start();
}

VA(0x00718ed0, 0x256)
t_combat_spell::t_action_list t_armageddon::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list                    list;
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	double                           value = 0.0;

	for (; iterator != end; iterator++)
	{
		if (can_affect(*m_caster, m_spell, **iterator))
			value += ai_weight(**iterator);
	}
	if (value <= 0.0)
		return t_action_list(0);
	list.push_back(new t_combat_ai_spell_action(m_battlefield, this, value));
	return list;
}

VA(0x00719130, 0x1b4)
void t_armageddon::impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, bool mirrored)
{
	t_map_point_2d     cell = get_cell(position);
	t_combat_creature* creature = m_battlefield.get_creature(cell);
	int                power = attacker->get_spell_power(m_spell);

	// Evidence: place and length of the assertion are those of the debug build, the words
	// are ours; a question for the parameter fits, two comparisons of the power would too.
	assert(!mirrored);
	if (creature != NULL)
		cast_on(attacker, creature, power, mirrored);
	place_fireball(position, mirrored);
	m_battlefield.update_state();
}

t_fireball_releaser::t_fireball_releaser(t_battlefield& battlefield) : t_idle_processor(1, 50), t_counted_animation(battlefield)
{
}

void t_fireball_releaser::add(t_map_point_2d const& target)
{
	m_targets.push_back(target);
}

void t_fireball_releaser::set(t_armageddon* spell)
{
	m_spell = spell;
}

// Throws a missile at one of the creatures that are left, drawn at random. All of them come from
// the upper left and out of the sky.
VA(0x00719380, 0x33e)
void t_fireball_releaser::on_idle()
{
	int                                                           count = 1;
	t_map_point_2d                                                target;
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                end;
	t_map_point_3d                                                start;
	t_map_point_3d                                                offset;
	float                                                         distance = 640.0;
	double                                                        angle = k_pi;
	double                                                        elevation = k_pi * 0.25;

	offset.row = -sin(angle) * distance;
	offset.column = cos(angle) * distance;
	offset.height = sin(elevation) * distance;
	handler = add_3rd_argument(bound_handler(*m_spell, &t_armageddon::impact), false);

	while (count-- != 0)
	{
		int index = random(m_targets.size());

		target = m_targets[index];
		m_targets.erase(m_targets.begin() + index);
		end = m_battlefield.get_cell_center(target);
		start = compute_origin(end, offset);
		m_battlefield.launch_missile(k_missile_armageddon, *m_spell->get_caster(), start, end, handler, get_action_message());
		if (m_targets.empty())
		{
			animation_ended();
			suspend_idle_processing();
			return;
		}
	}
}

VA(0x007196c0, 0x162)
t_map_point_3d t_fireball_releaser::compute_origin(t_map_point_3d const& target, t_map_point_3d const& offset) const
{
	t_map_point_3d sum(0, 0, 0);
	t_map_point_3d result = target;
	t_map_point_2d cell;
	t_map_point_3d step = offset << k_subcell_shift;
	int            length = abs(offset.column);

	if (length < abs(offset.row))
		length = abs(offset.row);

	int count = length >> k_subcell_shift;

	for (int i = 0; i < count; i++)
	{
		sum += step;

		t_map_point_3d point = target + sum / length;

		cell = point;

		if (!m_battlefield.is_valid(cell >> k_subcell_shift))
			break;
		result = point;
	}
	return result;
}

void t_fireball_releaser::start()
{
	resume_idle_processing();
}

class t_cloud_of_confusion : public t_area_spell
{
public:
	t_cloud_of_confusion(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual void cast(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power, bool mirrored);
	virtual void show_impact(t_map_point_2d position, bool mirrored);
}; // SIZE(t_cloud_of_confusion, 0x40)

t_combat_spell_registration<t_cloud_of_confusion> const k_cloud_of_confusion_registration(k_spell_cloud_of_confusion);

t_cloud_of_confusion::t_cloud_of_confusion(t_battlefield& battlefield, t_spell spell) : t_area_spell(battlefield, spell)
{
}

VA(0x00719900, 0x127)
bool t_cloud_of_confusion::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                   bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	return m_battlefield.cast_spell(*caster, *target, k_spell_confusion, message, power);
}

// The creature loses its next action. Nothing is won by that if it does not live so long, or if the
// caster has nobody else who can use the time.
VA(0x00719a30, 0xe3)
double t_cloud_of_confusion::ai_weight(t_combat_creature const& target) const
{
	if (target.is_incapacitated() || target.get_controller() == m_caster->get_controller())
		return 0.0;
	if (m_battlefield.get_active_creature_count(m_caster->get_controller()) < 2)
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, false) || !spellcasting_is_worthwhile(m_battlefield, true))
		return 0.0;
	if (get_approximate_lifespan(m_battlefield, target) < 2)
		return 0.0;
	return target.get_ai_value_per_action() * m_caster->get_spell_chance(target, m_spell) * 0.01;
}

double t_cloud_of_confusion::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x00719b20, 0x9f)
void t_cloud_of_confusion::cast(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power, bool mirrored)
{
	t_impact_data data;

	data.power = power;
	data.mirrored = mirrored;
	impact(caster, get_cell_center(position), data);
}

DATA_AT(0x00aba7e8)
static t_combat_actor_model_cache_set s_cloud_cache("spells.cloud of confusion");

VA(0x00719d10, 0x3f)
void t_cloud_of_confusion::show_impact(t_map_point_2d position, bool mirrored)
{
	place_spell(s_cloud_cache.get(m_battlefield.get_model_scale()), position, mirrored);
}

class t_choking_gas : public t_fireball
{
public:
	t_choking_gas(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);

protected:
	virtual void show_impact(t_map_point_2d position, bool mirrored);
}; // SIZE(t_choking_gas, 0x40)

t_combat_spell_registration<t_choking_gas> const k_choking_gas_registration(k_spell_choking_gas);

t_choking_gas::t_choking_gas(t_battlefield& battlefield, t_spell spell) : t_fireball(battlefield, spell)
{
}

VA(0x00719e20, 0x187)
bool t_choking_gas::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	if (!m_battlefield.check_resistance(*caster, *target, m_spell))
		return false;

	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, m_spell, message);
	target->set_animation(k_combat_actor_action_flinch, message);
	target->set_spell(m_spell, message, power, k_spell_source_cast);
	return true;
}

double t_choking_gas::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x00719fb0, 0x140)
void t_choking_gas::show_impact(t_map_point_2d position, bool mirrored)
{
	static t_combat_actor_model_cache_set cache("spells.choking gas");

	place_spell(cache.get(m_battlefield.get_model_scale()), position, mirrored);
}

class t_cloud_of_despair : public t_choking_gas
{
public:
	t_cloud_of_despair(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   show_impact(t_map_point_2d position, bool mirrored);
}; // SIZE(t_cloud_of_despair, 0x40)

t_combat_spell_registration<t_cloud_of_despair> const k_cloud_of_despair_registration(k_spell_despair);

t_cloud_of_despair::t_cloud_of_despair(t_battlefield& battlefield, t_spell spell) : t_choking_gas(battlefield, spell)
{
}

double t_cloud_of_despair::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0071a1d0, 0x3f)
void t_cloud_of_despair::show_impact(t_map_point_2d position, bool mirrored)
{
	place_spell(s_cloud_cache.get(m_battlefield.get_model_scale()), position, mirrored);
}
}
