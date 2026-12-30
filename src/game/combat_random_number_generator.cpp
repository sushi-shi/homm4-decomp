// The random numbers of a combat.
#include "precompiled.h"
#include "combat_random_number_generator.h"

#include "battlefield.h"
#include "random.h"

// How many numbers follow each seed that is kept.
i32 const k_numbers_per_seed = 128;
// The purposes from this one on ask for places. A row or a column is always below 200.
t_combat_random_purpose const k_first_place_purpose = k_combat_random_path_bend;
i32 const k_place_count = 200;

bool t_combat_random_number_generator::t_key::operator<(t_key const& other) const
{
	if (purpose < other.purpose)
		return true;
	if (purpose > other.purpose)
		return false;
	if (id_1 < other.id_1)
		return true;
	if (id_1 > other.id_1)
		return false;
	return id_2 < other.id_2;
}

t_combat_random_number_generator::t_combat_random_number_generator(i32 seed, t_battlefield const* battlefield)
	: m_battlefield(battlefield), m_seed(seed)
{
}

// All numbers of a combat stand in one long sequence, and the place in it follows from what is
// asked: the second number for creature 5 and creature 7 and purpose 3, with 20 creatures, is
// ((2 * 44 + 3) * 20 + 7) * 20 + 5 = 36545. So the order in which the numbers are asked for does
// not matter. To come to a place the generator runs from the start; the seed after every 128
// numbers is kept, so that the next time it has at most 127 to go.
//
//               +-------+---------+----------+----------+
//     place     | count | purpose |   id_2   |   id_1   |
//               +-------+---------+----------+----------+
//     each of           |   44    | id_count | id_count |  200 where the ids are a row and a column
//
//     place     0          128          256          384
//               +-----------+------------+------------+----
//     seed      m_seed      m_seeds[0]   m_seeds[1]   m_seeds[2]
i32 t_combat_random_number_generator::operator()(i32 id_1, i32 id_2, t_combat_random_purpose purpose)
{
	u32 id_count = purpose < k_first_place_purpose ? m_battlefield->get_last_battlefield_id() : k_place_count;

	id_2 %= id_count;
	id_1 %= id_count;

	std::pair<t_counts::iterator, bool> result;

	result = m_counts.insert(t_counts::value_type(t_key(id_1, id_2, purpose), 0));

	i32 count = ++result.first->second;

	// The place in the sequence, and the last seed that is kept before it.
	u32 number = ((count * k_combat_random_purpose_count + purpose) * id_count + id_2) * id_count + id_1;
	t_random_number_generator generator(m_seed);
	i32                       block = number / k_numbers_per_seed - 1;

	if (block >= m_seeds.size())
	{
		i32 size = block + 1;

		block = m_seeds.size() - 1;
		m_seeds.resize(size);
	}
	if (block >= 0)
		generator.set_seed(m_seeds[block]);

	i32 i = (block + 1) * k_numbers_per_seed;

	while (i < number)
	{
		generator();
		i++;
		if (i > 0 && i % k_numbers_per_seed == 0)
			m_seeds[i / k_numbers_per_seed - 1] = generator.get_seed();
	}
	return generator();
}

void t_combat_random_number_generator::set_seed(i32 seed)
{
	m_seed = seed;
	m_counts.clear();
	m_seeds.clear();
}

double t_combat_random_number_generator::operator()(double maximum, i32 id_1, i32 id_2, t_combat_random_purpose purpose)
{
	double div = (*this)(id_1, id_2, purpose) * (1.0 / 32767.0);

	assert(div >= 0.0);
	assert(div <= 1.0);
	return maximum * div;
}
