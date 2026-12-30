#include "precompiled.h"
#include "spell_artifact_cost.h"

#include <stdlib.h>
#include <string.h>
#include <string>

#include "artifact_properties.h"
#include "pointer_cache.h"
#include "string_insensitive_compare.h"
#include "table.h"

namespace
{
	// The columns of the table of the costs.
	enum t_cost_column
	{
		k_column_artifact_type,
		k_column_spell_level,
		k_column_cost
	};
}

static int const k_level_count = 5;

DATA_AT(0x00ac70c8)
static t_pointer_cache<t_table> g_cost_table("spell_artifact_costs");
DATA_AT(0x00ac70b8)
static std::string const k_scroll_name("scroll");
DATA_AT(0x00ac70a8)
static std::string const k_parchment_name("parchment");

DATA_AT(0x00ac70d0)
static int  g_parchment_costs[k_level_count] = { 0 };
DATA_AT(0x00ac70e4)
static int  g_scroll_costs[k_level_count] = { 0 };
DATA_AT(0x00ac70f8)
static bool g_is_initialized = false;

static void fill_gaps(int* costs)
{
	int i;

	for (i = 0; i < k_level_count; i++)
	{
		if (costs[i] == 0)
		{
			if (i == 0)
				costs[i] = 500;
			else
				costs[i] = costs[i - 1] * 2;
		}
	}
}

// A level that is missing costs twice as much as the one below it.
VA(0x0085f0c0, 0x228)
void initialize()
{
	g_is_initialized = true;
	memset(g_scroll_costs, 0, sizeof(g_scroll_costs));
	memset(g_parchment_costs, 0, sizeof(g_parchment_costs));

	t_cached_ptr<t_table>   table = g_cost_table.get();
	t_table::const_iterator row;

	row = table->begin();
	while (row != table->end())
	{
		std::string name = (*row)[k_column_artifact_type];
		int*        costs = NULL;

		if (string_insensitive_compare(name, k_scroll_name) == 0)
			costs = g_scroll_costs;
		else if (string_insensitive_compare(name, k_parchment_name) == 0)
			costs = g_parchment_costs;
		if (costs != NULL)
		{
			int level = atoi((*row)[k_column_spell_level].c_str());

			if (level >= 1 && level <= k_level_count)
				costs[level - 1] = atoi((*row)[k_column_cost].c_str());
		}
		++row;
	}
	fill_gaps(g_scroll_costs);
	fill_gaps(g_parchment_costs);
}

VA(0x0085f2f0, 0x47)
int get_spell_artifact_cost(t_artifact_type artifact, int spell_level)
{
	if (!g_is_initialized)
		initialize();
	if (spell_level < 1)
		spell_level = 1;
	if (artifact == k_artifact_parchment)
		return g_parchment_costs[spell_level - 1];
	if (artifact == k_artifact_scroll)
		return g_scroll_costs[spell_level - 1];
	return get_cost(artifact);
}
