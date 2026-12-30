#include "precompiled.h"

#include "resurrection_spell.h"

#include "battlefield.h"
#include "battlefield_window.h"
#include "bitmap_cursor.h"
#include "bitmap_group_cache.h"
#include "can_cast.h"
#include "combat_ai.h"
#include "combat_ai_spell_single_action.h"
#include "combat_spell_registration.h"
#include "combat_target.h"
#include "combat_window.h"
#include "creature.h"
#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "game_time.h"
#include "hero.h"
#include "main_window.h"
#include "missile_type.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "spell_properties.h"
#include "summoning_spell.h"

namespace
{
	t_combat_spell_registration<t_resurrection_spell> const k_resurrection_registration(k_spell_resurrection);
}

t_resurrection_spell::t_resurrection_spell(t_battlefield& battlefield, t_spell spell)
	: t_combat_spell_single_target(battlefield, spell)
{
}

VA(0x00803a70, 0xd6)
t_resurrection_spell::~t_resurrection_spell()
{
	if (m_menu != NULL)
		m_menu->close();
}

VA(0x00803b50, 0x15)
int t_resurrection_spell::get_basic_health_power() const
{
	return m_caster->get_spell_power(m_spell);
}

VA(0x00803b70, 0x60)
int t_resurrection_spell::get_health_power(t_combat_creature const& target) const
{
	int power = get_basic_health_power();
	int maximum = target.get_wounds() + target.get_salvageable_bodies() * target.get_hit_points();

	if (power > maximum)
		power = maximum;
	return power;
}

VA(0x00803bd0, 0x1fc)
t_combat_creature_list t_resurrection_spell::get_targets(t_screen_point const& point) const
{
	t_combat_creature_list targets;
	bool                   defender = get_caster()->belongs_to_defender();
	t_battlefield&         battlefield = m_battlefield;

	targets = battlefield.get_resurrection_targets(point, defender, m_spell);
	if (targets.empty())
	{
		t_combat_creature* creature = battlefield.creature_hit_test(point);

		if (creature != NULL && can_cast_on(creature, NULL))
			targets.push_back(creature);
	}
	return targets;
}

double t_resurrection_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x00803dd0, 0x138)
double t_resurrection_spell::ai_weight(t_combat_creature const& target) const
{
	int    power = get_health_power(target);
	double value = target.get_ai_value_per_hit() * power;

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		value *= 10.0;
	else
		value *= get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

VA(0x00803f10, 0x10a)
bool t_resurrection_spell::can_cast(t_screen_point const& point) const
{
	t_map_point_2d cell;

	if (!m_battlefield.cell_hit_test(point, cell))
		return false;
	if (!m_battlefield.can_see_cell(*get_caster(), cell))
		return false;
	return !get_targets(point).empty();
}

VA(0x00804020, 0x11f)
void t_resurrection_spell::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*target, m_spell, message);
	if (target->get_number() == 0)
		target->show_resurrection(message);
	target->resurrect(get_health_power(*target), true);
}

static t_external_string const k_text_resurrect("resurrect.spells");

static t_external_string const k_text_heal("heal.spells");

VA(0x008045f0, 0x117)
static std::string get_name_text(t_combat_creature* creature, int number)
{
	if (creature->get_hero() == NULL)
		return format_string("%i ", number) + creature->get_name(false, number);
	return creature->get_name(false);
}

VA(0x00804360, 0x28b)
std::string t_resurrection_spell::get_text(t_combat_creature* creature)
{
	int power = get_health_power(*creature);

	if (power <= creature->get_wounds())
		return replace_keywords(k_text_heal, "%creatures", creature->get_name(false));

	std::string name;
	// Retail bug: one too many if the hit points come out even, and they do whenever the spell can
	// raise all the dead. t_combat_creature::resurrect rounds up.
	int         number = (power - creature->get_wounds()) / creature->get_hit_points() + 1;

	name = get_name_text(creature, number);
	return replace_keywords(k_text_resurrect, "%creatures", name);
}

VA(0x00804710, 0x278)
t_mouse_window* t_resurrection_spell::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_map_point_2d         position;
	t_combat_creature_list targets;
	t_combat_creature*     creature = get_caster();
	t_battlefield&         battlefield = m_battlefield;
	int                    number = 0;
	t_mouse_window*        cursor = m_battlefield.get_blocked_cursor();

	if (!battlefield.cell_hit_test(point, position))
		return cursor;
	targets = get_targets(point);
	number = targets.size();

	if (number == 0)
	{
		// Evidence: the game looks the cell up and does not use it. The debug build has a call of
		// the length of the last line behind it, and none beside get_caster() above.
		t_battlefield_cell& cell = battlefield.get_cell(position);
		bool                defender = creature->belongs_to_defender(); // Dead in retail (never read)

		battlefield.select_target(NULL);
		targets = battlefield.get_creatures_with_casualties(point, true, true);
		number = targets.size();
		if (number == 0)
			creature = battlefield.creature_hit_test(point);
		else
			creature = targets.front();
		if (creature == NULL)
			return cursor;
		cursor = m_battlefield.get_spell_cannot_cast_cursor();
		can_cast_on(creature, &help_text);
		return cursor;
	}

	creature = targets.front();
	m_battlefield.select_target(creature);
	help_text = get_text(creature);
	return get_spell_cursor();
}

// Leaves one creature of each type, the one with the most living members.
static void eliminate_duplicates(t_combat_creature_list& creatures)
{
	t_combat_creature_list::iterator iterator;
	t_combat_creature_list::iterator current;
	t_combat_creature_list::iterator other;

	iterator = creatures.begin();
	while (iterator != creatures.end())
	{
		current = iterator;
		++iterator;

		t_combat_creature* creature = *current;
		t_creature_type    type = creature->get_creature_type();

		if (type == k_creature_none)
			continue;
		for (other = current, ++other; other != creatures.end(); ++other)
		{
			t_combat_creature* candidate = *other;

			if (candidate->get_creature_type() != type)
				continue;

			if (candidate->get_number() < creature->get_number())
				std::swap(*current, *other);
			break;
		}
		if (other == creatures.end())
			continue;
		creatures.erase(current);
	}
}

VA(0x00804990, 0x46d)
bool t_resurrection_spell::left_click(t_screen_point const& point)
{
	// Evidence: the debug build constructs a thing of four bytes in front of the list and never
	// uses it. That it is an iterator is a guess from its size.
	t_combat_creature_list::iterator current; // Dead in retail (never used)
	t_combat_creature_list           targets;
	// Evidence: the game calls get_caster() here and does not use the result; for what is a guess.
	bool                             defender = get_caster()->belongs_to_defender(); // Dead in retail (never read)

	targets = get_targets(point);

	int number = targets.size();

	if (number == 0)
		return false;
	eliminate_duplicates(targets);
	if (targets.size() == 1)
	{
		resurrect(targets.front().get());
		return true;
	}

	t_combat_creature_list::iterator iterator;
	t_counted_ptr<t_combat_creature> creature;
	t_handler                        handler;
	t_window*                        window = t_window::get_modal_window();

	m_menu = new t_scroll_menu(window);
	for (iterator = targets.begin(); iterator != targets.end(); iterator++)
	{
		creature = *iterator;
		handler = add_argument(bound_handler(*this, &t_resurrection_spell::resurrect), creature);
		m_menu->add_item(get_text(creature), handler);
	}
	m_menu->open(get_mouse_position(window));
	m_battlefield.get_window()->set_help_balloon_text("");
	return true;
}

VA(0x00804e00, 0xc4)
void t_resurrection_spell::resurrect(t_counted_ptr<t_combat_creature> creature)
{
	m_target = creature;
	if (!m_is_from_artifact)
		get_caster()->set_default_spell(m_spell);
	m_battlefield.begin_spell(creature);
}

namespace
{
	t_combat_spell_registration<t_rebirth_spell> const k_rebirth_registration(k_spell_rebirth);
}

t_rebirth_spell::t_rebirth_spell(t_battlefield& battlefield, t_spell spell)
	: t_resurrection_spell(battlefield, spell)
{
}

VA(0x00804ff0, 0x239)
bool t_rebirth_spell::begin_casting()
{
	std::string reason;

	m_target = get_caster();
	if (!::can_cast(*get_caster(), m_spell, *m_target, &reason))
	{
		ok_dialog(reason);
		return false;
	}
	if (m_battlefield.get_state() == k_combat_state_player_turn && m_battlefield.get_combat_window()->is_networked_combat())
		initiate_remote_casting();
	m_battlefield.begin_action(false);
	execute(*get_caster());
	return true;
}

VA(0x00805230, 0xd2)
void t_rebirth_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	m_target = get_caster();
	m_battlefield.begin_action(false);
	execute(*get_caster());
}

VA(0x00805310, 0xb2)
void t_rebirth_spell::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

VA(0x008053d0, 0x1ca)
t_combat_spell::t_action_list t_rebirth_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list      list;
	t_combat_creature& creature = ai.get_actor();

	if (::can_cast(creature, m_spell, creature, NULL))
		list.push_back(new t_combat_ai_spell_single_action(m_battlefield, this, &creature, false));
	return list;
}

namespace
{
	class t_animate_dead : public t_resurrection_spell
	{
	public:
		t_animate_dead(t_battlefield& battlefield, t_spell spell);

		virtual double                 ai_weight(t_combat_creature const& target) const;
		virtual void                   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
		virtual double                 get_cancel_weight(t_combat_creature const& target) const;
		virtual t_combat_creature_list get_targets(t_screen_point const& point) const;
		virtual t_creature_type        get_creature_type(t_combat_creature const& target) const;

	protected:
		int                                      get_bodies_affected(t_combat_creature* creature) const;
		virtual int                              get_health_power(t_combat_creature const& target) const;
		virtual std::string                      get_text(t_combat_creature* creature);
		virtual t_counted_ptr<t_combat_creature> create_creature(t_counted_ptr<t_combat_creature> target, double scale, bool defender);
	}; // SIZE(t_animate_dead, 0x40)

	t_combat_spell_registration<t_animate_dead> const k_animate_dead_registration(k_spell_animate_dead);
	t_combat_spell_registration<t_animate_dead> const k_death_call_registration(k_spell_death_call);
}

t_animate_dead::t_animate_dead(t_battlefield& battlefield, t_spell spell)
	: t_resurrection_spell(battlefield, spell)
{
}

VA(0x008056e0, 0x19d)
double t_animate_dead::ai_weight(t_combat_creature const& target) const
{
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_battle_length(m_battlefield) < 2)
		return 0.0;
	return t_resurrection_spell::ai_weight(target);
}

VA(0x00805880, 0x16)
t_creature_type t_animate_dead::get_creature_type(t_combat_creature const& target) const
{
	return target.get_creature_type();
}

VA(0x008058a0, 0x4c)
int t_animate_dead::get_health_power(t_combat_creature const& target) const
{
	int power = get_basic_health_power();
	int maximum = target.get_salvageable_bodies() * target.get_hit_points();

	if (power > maximum)
		power = maximum;
	return power;
}

VA(0x008058f0, 0x503)
void t_animate_dead::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_battlefield&          battlefield = m_battlefield;
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	battlefield.start_animation(*target, m_spell, message);

	int                              bodies = get_bodies_affected(target);
	int                              hits = get_health_power(*target);
	t_combat_creature&               caster = *get_caster();
	double                           scale = battlefield.get_model_scale();
	bool                             defender = caster.get_controller();
	t_counted_ptr<t_combat_creature> creature;

	creature = battlefield.find_summoned_creature(m_spell, get_creature_type(*target), caster.get_controller());
	if (creature != NULL)
	{
		creature->add_creatures(hits);
		if (target->get_number() == 0 && target->get_salvageable_bodies() <= bodies)
			target->fade_out(message);
	}
	else
	{
		creature = create_creature(target, scale, defender);
		creature->set_number(0);
		if (!place_summoned_creature(caster, creature))
			return;
		if (target->get_number() == 0 && target->get_salvageable_bodies() <= bodies)
		{
			if (target->get_cell_position() != creature->get_cell_position()
			    || target->get_creature_type() != creature->get_creature_type())
				target->fade_out(message);
			else
			{
				target->set_alpha(m_battlefield, 0);

				t_direction direction = target->get_current_direction();

				creature->set_current_direction(direction);
				creature->set_alpha(m_battlefield, k_opaque_alpha);
			}
			target->set_normal_alpha(0);
		}
		creature->set_current_action(k_combat_actor_action_die);
		creature->set_spell(m_spell, message, 0, k_spell_source_cast);
		battlefield.place_object(creature, t_map_point_2d(creature->get_position()));
		creature->show_resurrection(message);
	}
	target->remove_bodies(bodies);
	creature->resurrect(hits, true);
	play_sound();
	if (creature->get_alpha() < k_opaque_alpha)
		creature->fade_in(message);
	battlefield.set_spell(NULL);
}

double t_animate_dead::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_ai_value(target.get_total_hits());

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x00805e00, 0x188)
t_combat_creature_list t_animate_dead::get_targets(t_screen_point const& point) const
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator iterator;
	t_combat_creature_list::iterator current;
	// Evidence: the game makes and destroys a string that it does not use.
	std::string                      reason;

	targets = m_battlefield.get_creatures_with_casualties(point, true, true);
	iterator = targets.begin();
	while (iterator != targets.end())
	{
		current = iterator;
		iterator++;
		if (!::can_cast(*m_caster, m_spell, **current, NULL))
			targets.erase(current);
	}
	return targets;
}

int t_animate_dead::get_bodies_affected(t_combat_creature* creature) const
{
	int power = get_basic_health_power();
	int bodies = (power + creature->get_hit_points() - 1) / creature->get_hit_points();
	int maximum = creature->get_salvageable_bodies();

	if (bodies > maximum)
		bodies = maximum;
	return bodies;
}

static t_external_string const k_text_animate_dead("animate_dead.spells");

VA(0x008060a0, 0x1c4)
std::string t_animate_dead::get_text(t_combat_creature* creature)
{
	int         bodies = get_bodies_affected(creature);
	std::string name;

	name = get_name_text(creature, bodies);
	return replace_keywords(k_text_animate_dead, "%creatures", name);
}

VA(0x00806270, 0x1ad)
t_counted_ptr<t_combat_creature> t_animate_dead::create_creature(t_counted_ptr<t_combat_creature> target, double scale, bool defender)
{
	t_creature_stack* stack;

	if (target->get_hero() == NULL)
		stack = new t_creature(target->get_creature_type(), get_bodies_affected(target));
	else
		stack = target->get_hero();

	// Evidence: the game asks for the army and gives none to the creature.
	t_creature_array& army = m_battlefield.get_army(get_caster()->get_controller());

	return new t_combat_creature(m_battlefield, stack, t_creature_array::k_no_slot, NULL, scale, defender);
}

namespace
{
	class t_raise_undead : public t_animate_dead
	{
	public:
		t_raise_undead(t_battlefield& battlefield, t_spell spell)
			: t_animate_dead(battlefield, spell)
		{
		}

		virtual double          ai_weight(t_combat_creature const& target) const;
		virtual t_creature_type get_creature_type(t_combat_creature const& target) const;

	protected:
		virtual int                              get_basic_health_power() const;
		virtual int                              get_health_power(t_combat_creature const& target) const;
		virtual std::string                      get_text(t_combat_creature* creature);
		int                                      get_undead_number(t_combat_creature const* creature) const;
		virtual t_counted_ptr<t_combat_creature> create_creature(t_counted_ptr<t_combat_creature> target, double scale, bool defender);
	}; // SIZE(t_raise_undead, 0x40)

	t_combat_spell_registration<t_raise_undead> const k_raise_ghost_registration(k_spell_raise_ghost);
	t_combat_spell_registration<t_raise_undead> const k_raise_skeletons_registration(k_spell_raise_skeletons);
	t_combat_spell_registration<t_raise_undead> const k_raise_vampires_registration(k_spell_raise_vampires);
}

VA(0x00806480, 0xf)
t_creature_type t_raise_undead::get_creature_type(t_combat_creature const& target) const
{
	return get_summoned_creature(m_spell);
}

VA(0x00806490, 0x1bc)
t_counted_ptr<t_combat_creature> t_raise_undead::create_creature(t_counted_ptr<t_combat_creature> target, double scale, bool defender)
{
	t_creature_type   type = get_summoned_creature(m_spell);
	t_creature_stack* stack = new t_creature(type, get_undead_number(target));
	// Evidence: the game asks for the army and gives none to the creature.
	t_creature_array& army = m_battlefield.get_army(get_caster()->get_controller());

	return new t_combat_creature(m_battlefield, stack, t_creature_array::k_no_slot, NULL, scale, defender);
}

VA(0x00806650, 0x119)
double t_raise_undead::ai_weight(t_combat_creature const& target) const
{
	t_creature_type type = get_summoned_creature(m_spell);

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_battle_length(m_battlefield) < 2)
		return 0.0;
	return get_summoning_value(*m_caster, target, type, get_undead_number(&target));
}

VA(0x00806770, 0x33)
int t_raise_undead::get_basic_health_power() const
{
	t_creature_type type = get_summoned_creature(m_spell);
	int             hit_points = get_traits(type).hit_points;

	return m_caster->get_spell_power(m_spell) * hit_points;
}

VA(0x008067b0, 0xa3)
int t_raise_undead::get_health_power(t_combat_creature const& target) const
{
	t_creature_type type = get_summoned_creature(m_spell);
	int             hit_points = get_traits(type).hit_points;

	return get_undead_number(&target) * hit_points;
}

int t_raise_undead::get_undead_number(t_combat_creature const* creature) const
{
	int             number = m_caster->get_spell_power(m_spell);
	t_creature_type type = get_summoned_creature(m_spell);
	int             hit_points = get_traits(type).hit_points;
	int             bodies = creature->get_salvageable_bodies();
	int             hits = creature->get_hit_points() * bodies;

	if (number > bodies)
		number = bodies;
	hits = (hits + hit_points - 1) / hit_points;
	if (number > hits)
		number = hits;
	return number;
}

static t_external_string const k_text_raise_undead("raise_undead.spells");

VA(0x00806970, 0x2ef)
std::string t_raise_undead::get_text(t_combat_creature* creature)
{
	t_creature_type type = get_summoned_creature(m_spell);
	int             number = get_undead_number(creature);
	std::string     name;

	name = format_string("%i ", number) + get_creature_name(type, number, false, false);
	return replace_keywords(k_text_raise_undead, "%undead", name, "%the_creatures", creature->get_name(true));
}

namespace
{
	class t_acid : public t_animate_dead
	{
	public:
		t_acid(t_battlefield& battlefield, t_spell spell)
			: t_animate_dead(battlefield, spell)
		{
		}

		virtual void                   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
		virtual double                 get_cancel_weight(t_combat_creature const& target) const;
		virtual t_combat_creature_list get_targets(t_screen_point const& point) const;
		void                           potion_impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, bool mirrored);

	protected:
		virtual std::string get_text(t_combat_creature* creature);
	}; // SIZE(t_acid, 0x40)

	t_combat_spell_registration<t_acid> const k_acid_registration(k_spell_acid);
}

VA(0x00806c80, 0x1dc)
void t_acid::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_map_point_3d                                                end = target->get_body_center();
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                start;
	t_combat_action_message                                       message(*m_caster, get_action_text(false),
	                                                                      k_combat_action_message_priority_normal);

	start = m_caster->get_spell_origin();
	handler = add_3rd_argument(bound_handler(*this, &t_acid::potion_impact), false);
	m_battlefield.launch_missile(k_missile_potion, *m_caster, start, end, handler, message);
	m_battlefield.set_spell(this);
}

VA(0x00806e60, 0x256)
t_combat_creature_list t_acid::get_targets(t_screen_point const& point) const
{
	t_map_point_2d                   position;
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();
	t_combat_creature_list::iterator iterator = m_battlefield.creatures_begin();
	unsigned long                    time = get_time();
	bool                             is_over_cell = m_battlefield.cell_hit_test(point, position);

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* creature = *iterator;

		if (creature->get_alpha() == 0)
			continue;
		if (creature->get_number() > 0)
		{
			if (!can_affect(*m_caster, m_spell, *creature))
				continue;
		}
		else
		{
			if (creature->get_salvageable_bodies() == 0)
				continue;
		}
		if (!(is_over_cell && creature->in_footprint(position)) && !m_battlefield.object_hit_test(*creature, time, point))
			continue;
		targets.push_back(creature);
	}
	return targets;
}

VA(0x008070c0, 0x1ef)
void t_acid::potion_impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, bool mirrored)
{
	t_combat_action_message message(*attacker, get_action_text(mirrored), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*m_target, m_spell, message);
	if (m_target->get_number() == 0)
	{
		int bodies = m_target->get_salvageable_bodies();

		m_target->remove_bodies(bodies);
		m_target->fade_out(message);
		return;
	}
	m_target->set_spell(m_spell, message, 0, k_spell_source_cast);
	m_target->set_animation(k_combat_actor_action_flinch);
}

double t_acid::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

static t_external_string const k_text_destroy("destroy.spells");

VA(0x008073c0, 0x1d0)
std::string t_acid::get_text(t_combat_creature* creature)
{
	std::string text;

	if (creature->get_number() == 0)
	{
		int bodies = creature->get_salvageable_bodies();

		text = get_name_text(creature, bodies);
		return replace_keywords(k_text_destroy, "%creatures", text);
	}
	::can_cast(*m_caster, m_spell, *creature, &text);
	return text;
}

namespace
{
	// One creature dies and another one gets twice its hit points. The player first
	// chooses the one that dies.
	class t_sacrifice : public t_resurrection_spell
	{
	public:
		t_sacrifice(t_battlefield& battlefield, t_spell spell);

		virtual void                   begin_remote_casting(t_combat_target_list const& targets);
		virtual bool                   can_cast(t_screen_point const& point) const;
		virtual bool                   can_cast_on(t_combat_creature* target, std::string* reason) const;
		virtual void                   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
		virtual t_action_list          generate_combat_ai_action_list(t_combat_ai& ai);
		virtual t_mouse_window*        get_spell_cursor() const;
		virtual t_combat_creature_list get_targets(t_screen_point const& point) const;
		virtual int                    get_value(t_combat_creature* creature) const;
		virtual void                   initiate_remote_casting();
		virtual bool                   left_click(t_screen_point const& point);
		virtual t_mouse_window*        mouse_move(t_screen_point const& point, std::string& help_text);

	protected:
		void         do_resurrection(t_window* window, t_combat_action_message message);
		virtual int  get_basic_health_power() const;
		virtual void resurrect(t_counted_ptr<t_combat_creature> creature);

		t_counted_ptr<t_combat_creature> m_client; // the one that gets the hit points
		int                              m_health_power;
		t_bitmap_cursor                  m_client_cursor;
		t_bitmap_cursor                  m_sacrifice_cursor;
		bool                             m_is_choosing_sacrifice;
	}; // SIZE(t_sacrifice, 0x5c)

	t_combat_spell_registration<t_sacrifice> const k_sacrifice_registration(k_spell_sacrifice);
}

static t_bitmap_group_cache const k_sacrifice_cursor("cursor.combat.sacrifice");

static t_bitmap_group_cache const k_client_cursor("cursor.combat.sacrifice_client");

VA(0x008077d0, 0x129)
t_sacrifice::t_sacrifice(t_battlefield& battlefield, t_spell spell)
	: t_resurrection_spell(battlefield, spell)
{
	m_is_choosing_sacrifice = true;
	m_sacrifice_cursor.create(k_sacrifice_cursor.get());
	m_client_cursor.create(k_client_cursor.get());
}

VA(0x00807aa0, 0x22)
bool t_sacrifice::can_cast(t_screen_point const& point) const
{
	// Retail bug: the result is not returned.
	if (m_is_choosing_sacrifice)
		t_combat_spell_single_target::can_cast(point);
	return t_resurrection_spell::can_cast(point);
}

// Retail bug: the number is set only when the spell is cast. The line of help for the second
// creature asks for it before that, and gets whatever the memory held.
int t_sacrifice::get_basic_health_power() const
{
	return m_health_power;
}

static t_external_string const k_text_sacrifice_is("sacrifice.is.spells");

static t_external_string const k_text_sacrifice_are("sacrifice.are.spells");

VA(0x00807cf0, 0x355)
bool t_sacrifice::can_cast_on(t_combat_creature* target, std::string* reason) const
{
	if (m_is_choosing_sacrifice)
		return ::can_cast(*m_caster, m_spell, *target, reason);
	if (!::can_cast(*m_caster, k_spell_sacrifice_client, *target, reason))
		return false;
	if (target == m_client)
	{
		if (reason != NULL)
		{
			if (target->get_number() == 1)
				*reason = replace_keywords(k_text_sacrifice_is, "%the_creature", target->get_name(true));
			else
				*reason = replace_keywords(k_text_sacrifice_are, "%the_creatures", target->get_name(true));
		}
		return false;
	}
	return true;
}

VA(0x00808050, 0xd1)
void t_sacrifice::do_resurrection(t_window* window, t_combat_action_message message)
{
	m_battlefield.start_animation(*m_client, k_spell_resurrection, message);
	if (m_client->get_number() == 0)
		m_client->show_resurrection(message);
	m_client->resurrect(m_health_power, true);
}

VA(0x00808130, 0x21f)
void t_sacrifice::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_handler_1<t_window*>  handler;
	int                     number = m_target->get_number();
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	// Evidence: the debug build has an assertion here that compares two counted pointers of
	// the spell; that it is these two is a guess.
	assert(m_client != m_target);
	handler = add_2nd_argument(bound_handler(*this, &t_sacrifice::do_resurrection), message);
	m_health_power = target->get_total_hits() * 2;
	m_battlefield.start_animation(*m_target, k_spell_sacrifice, handler, message);
	m_target->clear_spell(k_spell_guardian_angel, message);
	m_target->kill_permanently(number, message);
	m_battlefield.set_spell(this);
}

VA(0x00808350, 0x155)
t_combat_creature_list t_sacrifice::get_targets(t_screen_point const& point) const
{
	t_combat_creature_list targets;

	targets = t_resurrection_spell::get_targets(point);
	targets.remove(m_target);
	return targets;
}

// Dead in retail (never called).
int t_sacrifice::get_value(t_combat_creature* creature) const
{
	return 0;
}

t_combat_spell::t_action_list t_sacrifice::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

VA(0x008084b0, 0xf)
t_mouse_window* t_sacrifice::get_spell_cursor() const
{
	if (m_is_choosing_sacrifice)
		return m_sacrifice_cursor.window;
	return m_client_cursor.window;
}

VA(0x008084c0, 0x21)
t_mouse_window* t_sacrifice::mouse_move(t_screen_point const& point, std::string& help_text)
{
	if (m_is_choosing_sacrifice)
		return t_combat_spell_single_target::mouse_move(point, help_text);
	return t_resurrection_spell::mouse_move(point, help_text);
}

static t_external_string const k_text_sacrifice_client("sacrifice_client.spells");

VA(0x00808600, 0xb7)
bool t_sacrifice::left_click(t_screen_point const& point)
{
	if (m_is_choosing_sacrifice)
	{
		t_combat_creature* creature = m_battlefield.creature_hit_test(point);

		if (creature == NULL)
			return false;
		if (!::can_cast(*m_caster, m_spell, *creature, NULL))
			return false;
		m_target = creature;
		m_battlefield.add_prompt(*creature, k_text_sacrifice_client);
		m_spell = k_spell_sacrifice_client;
		m_is_choosing_sacrifice = false;
		m_battlefield.get_window()->update_cursor();
		return true;
	}
	return t_resurrection_spell::left_click(point);
}

VA(0x008086c0, 0x81)
void t_sacrifice::resurrect(t_counted_ptr<t_combat_creature> creature)
{
	m_client = creature;
	m_battlefield.begin_spell(m_target);
}

VA(0x00808750, 0x18b)
void t_sacrifice::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	targets.push_back(t_combat_target(m_client));
	net_send_spell(k_spell_sacrifice, targets);
}

VA(0x008088e0, 0xfb)
void t_sacrifice::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator target = targets.begin();

	m_target = target->get_creature();
	target++;
	m_client = target->get_creature();
	m_spell = k_spell_sacrifice_client;
	m_battlefield.begin_spell(m_target);
}
