// The random numbers of a combat.
#include "precompiled.h"
#include "combat_random_number_generator.h"

#include "battlefield.h"
#include "random.h"
#include "va.h"

// How many numbers follow each seed that is kept.
int const k_numbers_per_seed = 128;
int const k_purpose_count = 44;
// These purposes ask for no creatures, but for places.
int const k_first_place_purpose = 30;
int const k_place_count = 200;

VA(0x00603570, 0x43)
bool t_combat_random_number_generator::t_key::operator<(t_key const& other) const
{
	if (purpose < other.purpose)
		return true;
	if (purpose > other.purpose)
		return false;
	if (creature_id_1 < other.creature_id_1)
		return true;
	if (creature_id_1 > other.creature_id_1)
		return false;
	return creature_id_2 < other.creature_id_2;
}

VA(0x006035c0, 0xc2)
t_combat_random_number_generator::t_combat_random_number_generator(long seed, t_battlefield const* battlefield)
	: m_battlefield(battlefield), m_seed(seed)
{
}

// Evidence: the result is declared first and then assigned. As an initialisation it has the same
// code with SP5, but with the compiler of the Chinese edition (VC6 without a service pack) a frame
// that is 8 bytes larger than in that edition.
VA(0x00603690, 0x1ae)
int t_combat_random_number_generator::operator()(int creature_id_1, int creature_id_2, int purpose)
{
	int id_count = purpose < k_first_place_purpose ? m_battlefield->get_last_battlefield_id() : k_place_count;

	creature_id_2 = unsigned(creature_id_2) % id_count;
	creature_id_1 = unsigned(creature_id_1) % id_count;

	std::pair<t_counts::iterator, bool> result;

	result = m_counts.insert(t_counts::value_type(t_key(creature_id_1, creature_id_2, purpose), 0));

	int count = ++result.first->second;

	// The place in one sequence of numbers, and the last seed that is kept before it.
	unsigned int number = ((count * k_purpose_count + purpose) * id_count + creature_id_2) * id_count + creature_id_1;
	t_random_number_generator generator(m_seed);
	int                       block = number / k_numbers_per_seed - 1;

	if (block >= m_seeds.size())
	{
		int size = block + 1;

		block = m_seeds.size() - 1;
		m_seeds.resize(size);
	}
	if (block >= 0)
		generator.set_seed(m_seeds[block]);
	for (int i = (block + 1) * k_numbers_per_seed; i < number;)
	{
		generator();
		i++;
		if (i > 0 && i % k_numbers_per_seed == 0)
			m_seeds[i / k_numbers_per_seed - 1] = generator.get_seed();
	}
	return generator();
}

VA(0x00603840, 0xe4)
void t_combat_random_number_generator::set_seed(long seed)
{
	m_seed = seed;
	m_counts.clear();
	m_seeds.clear();
}

// Evidence: the two asserts and the name of div are those of
// t_random_number_generator::operator()(double) in the debug map, whose callers ask this one now.
VA(0x00603930, 0x29)
double t_combat_random_number_generator::operator()(double maximum, int id_1, int id_2, int purpose)
{
	double div = (*this)(id_1, id_2, purpose) * (1.0 / 0x7fff);

	assert(div >= 0.0);
	assert(div <= 1.0);
	return maximum * div;
}
