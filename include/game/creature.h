// A stack of creatures of one kind.
#ifndef CREATURE_H
#define CREATURE_H

#include "fixed_ints.h"
#include "creature_stack.h"
#include "creature_traits.h"

class t_creature : public t_stack_with_backpack
{
public:
	t_creature();
	t_creature(t_creature_type type, i32 number);

	void                     add(t_creature const& other); // joins the two stacks
	t_creature_traits const& get_traits() const;

	virtual bool                               can_add(t_creature_type type) const;
	virtual bool                               can_add(t_creature_stack const& stack) const;
	virtual t_counted_ptr<t_creature_stack>    clone() const;
	virtual i32                                compute_scouting_range() const;
	virtual t_town_type                        get_alignment() const;
	virtual t_cached_ptr<t_adv_actor_model>    get_adv_model() const;
	virtual t_skill_mastery                    get_anti_stealth_level() const;
	virtual std::string                        get_army_name() const;
	virtual t_cached_ptr<t_combat_actor_model> get_combat_model(double scale) const;
	virtual i32                                get_combat_movement() const;
	virtual t_creature const*                  get_const_creature() const;
	virtual t_creature_type                    get_creature_type() const
	{
		return m_creature_type;
	}
	virtual i32                          get_damage_high() const;
	virtual i32                          get_damage_low() const;
	virtual float                        get_defense(bool ranged, t_creature_array const& army) const;
	virtual float                        get_defense_basic(bool ranged) const;
	virtual float                        get_defense_bonus(bool ranged) const;
	virtual float                        get_defense_reduction(bool ranged) const;
	virtual i32                          get_experience_value(i32 count) const; // of the whole stack with k_whole_stack
	virtual i32                          get_hit_points() const;
	virtual void                         get_income(i32 day, t_material_array& result) const;
	virtual i32                          get_magic_resistance(i32 percentage, t_spell spell) const;
	virtual i32                          get_maximum_spell_points() const;
	virtual t_missile_type               get_missile_type() const;
	virtual i32                          get_morale(t_creature_array const& army) const;
	virtual i32                          get_move_cost(t_terrain_type terrain) const;
	virtual std::string                  get_name(bool with_article, i32 count = k_whole_stack) const;
	virtual i32                          get_number() const;
	virtual float                        get_offense(bool ranged) const;
	virtual float                        get_offense(bool ranged, t_creature_array const& army) const;
	virtual t_cached_ptr<t_bitmap_layer> get_portrait(i32 size, bool as_living) const;
	virtual std::string                  get_right_click_text() const;
	virtual i32                          get_shots() const;
	virtual i32                          get_speed() const;
	virtual i32                          get_speed(t_creature_array const& army) const;
	virtual i32                          get_spell_points() const;
	virtual i32                          get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data,
                                                      i32 number) const; // a negative number stands for that of the stack
	virtual t_skill_mastery              get_stealth_level() const;
	virtual i32                          get_stoning_chance() const;
	virtual bool                         has_ability(t_creature_ability ability) const;
	virtual bool                         is_active() const;
	virtual bool                         is_native_terrain(t_terrain_type terrain) const;
	virtual bool                         is_undead() const;
	virtual bool                         knows_spell(t_spell spell) const;
	virtual bool                         preplacement(t_adventure_map& map, i32 pass, t_player* player);
	virtual void                         process_new_day(t_player* player, bool creatures_grow, t_creature_array* army, i32 day);
	virtual bool                         read(std::streambuf& stream);
	virtual bool                         read_from_map(std::streambuf& stream);
	virtual void                         remove(i32 count);
	virtual bool                         write(std::streambuf& stream) const;

protected:
	virtual i32 get_luck_bonus(t_hero const& hero) const;
	virtual i32 get_morale_bonus(t_hero const& hero) const;

	t_creature_type m_creature_type;
	i32             m_number;
	i32             m_fraction; // of a creature that has grown, in 256ths
};

#endif
