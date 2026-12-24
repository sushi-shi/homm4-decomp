// The random numbers of a combat. Each number belongs to two creatures and to a purpose, so what one creature does leaves the
// numbers of the others alone, and a combat that is loaded again goes the same way.
//
// Evidence: partial. The constructor 0x006035C0, operator() (0x00603690) and the calls. The debug build does not have the class.
#ifndef COMBAT_RANDOM_NUMBER_GENERATOR_H
#define COMBAT_RANDOM_NUMBER_GENERATOR_H

class t_battlefield;

// What a number is for. The names are guesses, from the calls.
enum t_combat_random_purpose
{
	k_combat_random_damage              = 0,
	k_combat_random_steal_enchantment   = 13, // which of the spells
	k_combat_random_receive_enchantment = 14, // and who gets it
	k_combat_random_block               = 17,
	k_combat_random_chain_lightning     = 24,
	k_combat_random_luck                = 27,
	k_combat_random_morale              = 28
};

class t_combat_random_number_generator
{
public:
	t_combat_random_number_generator(long seed, t_battlefield const* battlefield);

	int operator()(int creature_id_1, int creature_id_2, int purpose); // creature ids: 0 for none
	int operator()(int maximum, int creature_id_1, int creature_id_2, int purpose);
	int operator()(int minimum, int maximum, int creature_id_1, int creature_id_2, int purpose);

	long get_seed() const
	{
		return m_seed;
	}
	void set_seed(long seed);

private:
	t_battlefield const* m_battlefield;
	long                 m_seed;
};

#endif
