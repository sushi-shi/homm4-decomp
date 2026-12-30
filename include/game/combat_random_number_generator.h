// The random numbers of a combat. Each number belongs to a purpose and to two creatures, or to
// one place, so what one creature does leaves the numbers of the others alone, and a combat that
// is loaded again goes the same way.
//
// Evidence: the constructor 0x006035c0, operator() (0x00603690) and the calls. The debug
// build does not have the class. The operators with a maximum are templates: their copies in
// combat_window (0x006376a0, 0x006376c0) and in panic (0x007d8950) stand among the instances of
// templates at the end of the unit, far behind the functions that call them.
#ifndef COMBAT_RANDOM_NUMBER_GENERATOR_H
#define COMBAT_RANDOM_NUMBER_GENERATOR_H

#include <map>
#include <vector>

class t_battlefield;

// What a number is for.
//
// Evidence: the purposes are named after the calls. operator() multiplies by 44, so there are 44
// of them, and two of them have no caller left. The code of leech_impact (0x00777150) depends on
// the number of names in front of it, and that is right with all 44.
enum t_combat_random_purpose
{
	k_combat_random_damage              = 0,
	k_combat_random_magic_resistance    = 1,
	k_combat_random_ai_melee            = 2, // 2 to 9: see t_abstract_combat_ai_action::set_weight
	k_combat_random_ai_move             = 3,
	k_combat_random_ai_ranged_area      = 4,
	k_combat_random_ai_ranged           = 5,
	k_combat_random_unknown_6           = 6, // nobody asks for it, nor for the next one
	k_combat_random_unknown_7           = 7,
	k_combat_random_ai_spell            = 8,
	k_combat_random_ai_spell_target     = 9,
	k_combat_random_ai_retreat          = 10,
	k_combat_random_ai_point            = 11,
	k_combat_random_curse               = 12, // which of the spells, see attack.cpp for this and the others of an attack
	k_combat_random_steal_enchantment   = 13, // which of the spells
	k_combat_random_receive_enchantment = 14, // and who gets it
	k_combat_random_summon_obstacle     = 15, // which of the obstacles
	k_combat_random_summon_place        = 16, // where the new creature stands
	k_combat_random_block               = 17,
	k_combat_random_stun                = 18,
	k_combat_random_freeze              = 19,
	k_combat_random_stone_gaze          = 20,
	k_combat_random_devouring           = 21,
	k_combat_random_blinding            = 22,
	k_combat_random_hypnotize           = 23,
	k_combat_random_chain_lightning     = 24,
	k_combat_random_berserk_melee       = 25, // which of the nearest creatures
	k_combat_random_berserk_ranged      = 26,
	k_combat_random_luck                = 27,
	k_combat_random_morale              = 28,
	k_combat_random_panic               = 29,

	// From here on the numbers belong to a row and a column, or to nothing: they decide about the
	// ground and the obstacles, before the combat begins.
	k_combat_random_path_bend           = 30, // of the ways that t_combat_obstacle_placer keeps free
	k_combat_random_path_start          = 31,
	k_combat_random_path_end            = 32,
	k_combat_random_gate_path_start     = 33,
	k_combat_random_obstacle            = 34, // which of them
	k_combat_random_obstacle_chance     = 35, // whether there is one
	k_combat_random_terrain             = 36,
	k_combat_random_terrain_center      = 37, // of the terrain on the adventure map
	k_combat_random_elevation           = 38,
	k_combat_random_texture             = 39,
	k_combat_random_river_start         = 40,
	k_combat_random_river_end           = 41,
	k_combat_random_river_bend          = 42,
	k_combat_random_seed                = 43, // the seed for the numbers of the battlefield itself
	k_combat_random_purpose_count       = 44
};

// The numbers of the creatures of a combat begin with 1. The name is ours.
int const k_no_battlefield_id = 0;

class t_combat_random_number_generator
{
public:
	t_combat_random_number_generator(long seed, t_battlefield const* battlefield);

	// 0 to 32767. The ids are those of two creatures, k_no_battlefield_id for none, or a row and a
	// column.
	int operator()(int id_1, int id_2, t_combat_random_purpose purpose);
	// 0 to count - 1
	template <class t_number>
	t_number operator()(t_number count, int id_1, int id_2, t_combat_random_purpose purpose)
	{
		return (*this)(id_1, id_2, purpose) % count;
	}
	// Both limits are possible results.
	template <class t_number>
	t_number operator()(t_number minimum, t_number maximum, int id_1, int id_2, t_combat_random_purpose purpose)
	{
		return (*this)(id_1, id_2, purpose) % (maximum - minimum + 1) + minimum;
	}
	double operator()(double maximum, int id_1, int id_2, t_combat_random_purpose purpose); // 0 to the maximum, both possible

	long get_seed() const
	{
		return m_seed;
	}
	void set_seed(long seed);

private:
	struct t_key
	{
		t_key(unsigned int new_id_1, unsigned int new_id_2, t_combat_random_purpose new_purpose)
			: id_2(new_id_2), purpose(new_purpose), id_1(new_id_1)
		{
		}

		bool operator<(t_key const& other) const;

		unsigned int            id_2;
		t_combat_random_purpose purpose;
		unsigned int            id_1;
	};

	typedef std::map<t_key, int> t_counts;

	t_battlefield const* m_battlefield;
	long                 m_seed;
	t_counts             m_counts; // how many numbers were asked for
	std::vector<long>    m_seeds;  // after every 128 numbers
}; // SIZE(t_combat_random_number_generator, 0x28)

#endif
