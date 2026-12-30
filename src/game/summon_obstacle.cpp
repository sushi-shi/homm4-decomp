// Rock Growth and Smoke, the two spells that put an obstacle on the battlefield.
#include "precompiled.h"

#include <list>
#include <string.h>
#include <string>

#include "attackable_obstacle.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_actor.h"
#include "combat_actor_model_cache.h"
#include "combat_object_model_cache.h"
#include "combat_obstacle_placer.h"
#include "combat_spell_cell_target.h"
#include "combat_spell_registration.h"
#include "compound_object_model.h"
#include "enum_operators.h"
#include "external_string.h"
#include "spell_actor_animation.h"

class t_summon_obstacle : public t_combat_spell_cell_target
{
public:
	t_summon_obstacle(t_battlefield& battlefield, t_spell spell);

	virtual void          execute(t_combat_creature& caster);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double        get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual bool can_cast_here(t_map_point_2d const& cell, std::string* reason) const;
	virtual int  get_footprint_size() const;
}; // SIZE(t_summon_obstacle, 0x44)

namespace
{
DATA_AT(0x00aceecc)
t_combat_spell_registration<t_summon_obstacle> const k_rock_growth_registration(k_spell_rock_growth);
}

t_summon_obstacle::t_summon_obstacle(t_battlefield& battlefield, t_spell spell) : t_combat_spell_cell_target(battlefield, spell)
{
}

DATA_AT(0x00aceeb8)
static t_external_string const k_text_too_close("too_close.spells");

static int const k_free_distance = 5; // in cells: nearer to an enemy nothing is placed

// Retail bug: `cell` is the middle of the rock, but can_place takes it for the corner at the back.
// So this looks one cell too far in both directions: the rock may grow into a friendly creature or
// an obstacle behind the middle, and is refused where something stands two cells in front of it.
// No player sees it, the table of the spells calls Rock Growth "Deleted".
VA(0x0087a590, 0x1dd)
bool t_summon_obstacle::can_cast_here(t_map_point_2d const& cell, std::string* reason) const
{
	if (!m_battlefield.can_place(cell, get_footprint_size()))
		return false;

	t_combat_creature_list::iterator iterator;
	t_combat_creature_list::iterator end;

	iterator = m_battlefield.creatures_begin();
	end = m_battlefield.creatures_end();
	for (; iterator != end; iterator++)
	{
		if ((*iterator)->get_number() == 0)
			continue;
		if (m_caster->is_friendly(**iterator))
			continue;

		int distance = (*iterator)->get_edge_distance(cell);

		if (distance < k_free_distance)
			break;
	}
	if (iterator == end)
		return true;
	if (reason != NULL)
		*reason = replace_spell_keywords(k_text_too_close, *m_caster, m_spell, *iterator);
	return false;
}

double t_summon_obstacle::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

// The most frequent terrain of a square of cells. The square grows until there is
// an ordinary terrain in it.
//
// Retail bug: the wider square is cut at the end of the rows and of the map, but not where they
// begin. There it counts cells of the row before, or memory in front of the map.
static t_terrain_type get_nearby_terrain(t_battlefield& battlefield, t_map_point_2d position, int size)
{
	int            total = 0;
	t_map_point_2d point;
	t_map_point_2d end;
	int            counts[k_basic_terrain_count];
	t_terrain_type result;
	t_terrain_type i;

	memset(counts, 0, sizeof(counts));
	while (total == 0)
	{
		int limit;

		point.row = position.row;
		end.row = position.row + size;
		limit = battlefield.get_size();
		if (end.row > limit)
			end.row = limit;
		for (; point.row < end.row; point.row++)
		{
			point.column = position.column;
			end.column = position.column + size;
			limit = battlefield.get_row_end(point.row);
			if (end.column > limit)
				end.column = limit;
			for (; point.column < end.column; point.column++)
			{
				t_terrain_type terrain = battlefield.get_cell(point).get_terrain_type();

				if (terrain >= k_basic_terrain_count)
					continue;
				counts[terrain]++;
				total++;
			}
		}
		position.row--;
		position.column--;
		size += 2;
	}

	result = k_terrain_grass;
	for (i = k_terrain_grass; i < k_basic_terrain_count; enum_incr(i))
	{
		if (counts[i] > counts[result])
			result = i;
	}
	return result;
}

// On dirt no rock has a weight: then nothing happens, and nothing is paid.
//
// Evidence: the local for the type and the return for a total of 0 are those of the debug build.
// The debug build fits `!total`, `total == 0` and `total <= 0` alike. Complete and the program
// 2.2 decide for `!total`; the other two and a test of the list give both of them other code.
VA(0x0087a770, 0x48b)
void t_summon_obstacle::execute(t_combat_creature& caster)
{
	std::vector<t_combat_header_obstacle_data> const& obstacles = get_obstacle_data();
	std::list<t_obstacle_weight>                      choices;
	int                                               total = 0;
	t_map_point_2d                                    position = m_target_cell - t_map_point_2d(1, 1);
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);
	t_terrain_type          terrain = get_nearby_terrain(m_battlefield, position, get_footprint_size());
	t_obstacle_weight       choice;
	t_obstacle_type         type;
	int                     i;

	for (i = 0; i < obstacles.size(); i++)
	{
		choice.data = &obstacles[i];
		if (!choice.data->model.can_be_summoned())
			continue;

		type = choice.data->model.get_type();
		choice.weight = get_weighting(type).terrain[terrain];
		if (choice.weight <= 0)
			continue;
		total += choice.weight;
		choices.push_back(choice);
	}
	if (!total)
		return;

	// Retail bug: the roll begins at 0, and an obstacle is taken at 0 too. So the first one of the
	// list comes one time in `total` too often and the last one too seldom: 6 and 4 times in 15 on
	// grass, where each of the three should have 5. (A last one of weight 1 would never come, but
	// no table has it: the weights are 5, 10, 20 and 30.)
	int roll = m_battlefield.get_random()(total, k_no_battlefield_id, caster.get_battlefield_id(),
	                                      k_combat_random_summon_obstacle);

	for (std::list<t_obstacle_weight>::iterator iterator = choices.begin(); iterator != choices.end(); iterator++)
	{
		choice = *iterator;
		roll -= choice.weight;
		if (roll <= 0)
			break;
	}

	std::string                 name = choice.data->name;
	double                      scale = m_battlefield.get_model_scale();
	t_combat_object_model_cache model = get_combat_object_model_cache(name, scale);
	int                         power = m_caster->get_spell_power(m_spell);
	t_attackable_obstacle*      obstacle = new t_attackable_obstacle(model, power);

	obstacle->place(m_battlefield, position << k_subcell_shift);
	obstacle->fade_in(m_battlefield, k_opaque_alpha, message);
	pay_cost();
	play_sound();
}

VA(0x0087ac00, 0x34)
t_combat_spell::t_action_list t_summon_obstacle::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

VA(0x0087ac40, 0x6)
int t_summon_obstacle::get_footprint_size() const
{
	return 3;
}

namespace
{
// A cloud of smoke, which nobody can see through.
class t_summon_smoke : public t_combat_spell_cell_target
{
public:
	t_summon_smoke(t_battlefield& battlefield, t_spell spell);

	virtual void          execute(t_combat_creature& caster);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double        get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual bool can_cast_here(t_map_point_2d const& cell, std::string* reason) const;
	virtual int  get_footprint_size() const;

	void impact(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position);
	void place_smoke();

	t_combat_object_model_cache           m_model_cache;
	t_cached_ptr<t_compound_object_model> m_model;
}; // SIZE(t_summon_smoke, 0x58)

DATA_AT(0x00aceeb4)
t_combat_spell_registration<t_summon_smoke> const k_smoke_registration(k_spell_smoke);

VA(0x0087ac70, 0x1af)
t_summon_smoke::t_summon_smoke(t_battlefield& battlefield, t_spell spell) : t_combat_spell_cell_target(battlefield, spell)
{
	m_model_cache = get_combat_object_model_cache("spells.smoke", m_battlefield.get_model_scale());
	m_model = m_model_cache.get();
}

VA(0x0087af00, 0x9)
double t_summon_smoke::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0087af10, 0x204)
void t_summon_smoke::execute(t_combat_creature& caster)
{
	t_map_point_3d                                                end;
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                start;
	t_map_point_2d                                                cell;
	t_combat_action_message message(caster, get_action_text(false), k_combat_action_message_priority_normal);

	start = caster.get_spell_origin();
	cell = start >> k_subcell_shift; // Dead in retail (never used): the debug build has it
	end = m_battlefield.get_cell_center(m_target_cell);
	handler = bound_handler(*this, &t_summon_smoke::impact);
	m_battlefield.launch_missile(k_missile_potion, caster, start, end, handler, message);
	pay_cost();
}

t_combat_spell::t_action_list t_summon_smoke::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

// Retail bug: `cell` is the middle of the cloud, but off_map takes it for the corner at the back,
// and impact asks for more: the picture of the cloud that spreads covers 7 cells and not 4. So on
// a strip along the left, the right and the lower edge of the battlefield (189 of the 4,243 cells
// that are allowed) the cursor allows the spell, the potion flies and the spell points are gone,
// but no smoke comes. On 69 other cells it is refused although it had room.
VA(0x0087b120, 0x1f)
bool t_summon_smoke::can_cast_here(t_map_point_2d const& cell, std::string* reason) const
{
	return !m_battlefield.off_map(get_footprint_size(), cell);
}

VA(0x0087b140, 0x6)
int t_summon_smoke::get_footprint_size() const
{
	return m_model->get_footprint_size().row;
}

// Retail bug: if the cloud has no room, nobody calls update_state. If the throw has lasted longer
// than the rest of the caster's movement, nothing goes on after it and the combat stands still.
// The potion flies 4 cells in a twentieth of a second, a hero of Chaos has 0.44 seconds left: from
// about 36 cells on.
VA(0x0087b150, 0x4cf)
void t_summon_smoke::impact(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position)
{
	t_counted_ptr<t_combat_actor>          actor;
	t_cached_ptr<t_combat_actor_model>     model;
	// Dead in retail (never used): the debug build calls the constructor of a point here.
	t_map_point_2d                         cell;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                                    count;
	t_battlefield&                         battlefield = m_battlefield;
	t_handler                              handler;
	static t_combat_actor_model_cache_set  models("spells.smoke");
	t_map_point_2d                         corner;
	int                                    size = get_footprint_size();
	int                                    half_size = (size - 1) / 2;
	t_combat_action_message                message(*caster, get_action_text(false), k_combat_action_message_priority_normal);
	t_counted_ptr<t_spell_actor_animation> animation;

	model = models.get(battlefield.get_model_scale());
	corner = m_target_cell;
	corner.row -= half_size;
	corner.column -= half_size;
	actor = new t_unsaved_combat_actor(&m_battlefield, model, k_combat_actor_action_cast_spell, k_direction_northeast);
	if (battlefield.off_map(*actor, corner))
		return;
	handler = bound_handler(*this, &t_summon_smoke::place_smoke);
	battlefield.place_object(actor, corner << k_subcell_shift);
	animation = new t_spell_actor_animation(m_battlefield, *actor, this, handler);
	animation->display_action_message(message);
	actor->set_animation(animation);
	play_sound();
}

VA(0x0087b630, 0x43)
void t_summon_smoke::place_smoke()
{
	t_map_point_2d corner;
	int            size = get_footprint_size();
	int            half_size = (size - 1) / 2;

	corner = m_target_cell;
	corner.row -= half_size;
	corner.column -= half_size;
	m_battlefield.place_obstacle(m_model_cache, corner << k_subcell_shift);
}
}
