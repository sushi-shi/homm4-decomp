// The random numbers of a combat. Each number belongs to two creatures and to a purpose, so
// what one creature does leaves the numbers of the others alone, and a combat that is loaded
// again goes the same way.
//
// Evidence: partial. The constructor 0x006035c0, operator() (0x00603690) and the calls. The debug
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
// Evidence: the names are guesses, from the calls.
enum t_combat_random_purpose
{
	k_combat_random_damage              = 0,
	k_combat_random_ai_melee            = 2, // 2 to 9: see t_abstract_combat_ai_action::set_weight
	k_combat_random_ai_move             = 3,
	k_combat_random_ai_ranged_area      = 4,
	k_combat_random_ai_ranged           = 5,
	k_combat_random_ai_spell            = 8,
	k_combat_random_ai_spell_target     = 9,
	k_combat_random_ai_retreat          = 10,
	k_combat_random_ai_point            = 11,
	k_combat_random_curse               = 12, // which of the spells, see attack.cpp for this and the others of an attack
	k_combat_random_steal_enchantment   = 13, // which of the spells
	k_combat_random_receive_enchantment = 14, // and who gets it
	k_combat_random_block               = 17,
	k_combat_random_stun                = 18,
	k_combat_random_freeze              = 19,
	k_combat_random_stone_gaze          = 20,
	k_combat_random_devouring           = 21,
	k_combat_random_blinding            = 22,
	k_combat_random_hypnotize           = 23,
	k_combat_random_chain_lightning     = 24,
	k_combat_random_luck                = 27,
	k_combat_random_morale              = 28,
	k_combat_random_panic               = 29
};

class t_combat_random_number_generator
{
public:
	t_combat_random_number_generator(long seed, t_battlefield const* battlefield);

	int operator()(int creature_id_1, int creature_id_2, int purpose); // creature ids: 0 for none
	template <class t_number>
	t_number operator()(t_number maximum, int creature_id_1, int creature_id_2, int purpose)
	{
		return (*this)(creature_id_1, creature_id_2, purpose) % maximum;
	}
	template <class t_number>
	t_number operator()(t_number minimum, t_number maximum, int creature_id_1, int creature_id_2, int purpose)
	{
		return (*this)(creature_id_1, creature_id_2, purpose) % (maximum - minimum + 1) + minimum;
	}
	double operator()(double maximum, int id_1, int id_2, int purpose);

	long get_seed() const
	{
		return m_seed;
	}
	void set_seed(long seed);

private:
	struct t_key
	{
		t_key(unsigned int new_creature_id_1, unsigned int new_creature_id_2, int new_purpose)
			: creature_id_2(new_creature_id_2), purpose(new_purpose), creature_id_1(new_creature_id_1)
		{
		}

		bool operator<(t_key const& other) const;

		unsigned int creature_id_2;
		int          purpose;
		unsigned int creature_id_1;
	};

	typedef std::map<t_key, int> t_counts;

	t_battlefield const* m_battlefield;
	long                 m_seed;
	t_counts             m_counts; // how many numbers were asked for
	std::vector<long>    m_seeds;  // after every 128 numbers
}; // SIZE(t_combat_random_number_generator, 0x28)

#endif
