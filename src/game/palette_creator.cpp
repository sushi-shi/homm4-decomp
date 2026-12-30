// Finds the best palette for a picture.
//
// Evidence: the debug build has t_palette_creator here. The linker left out every function of the
// file: see color_count.cpp.
#include "precompiled.h"

#include "palette_creator.h"

#include "pixel_24.h"

// Dead in retail (never called): the count of a color. The search is that of binary_find() in
// bitmap_group.cpp.
//
// Evidence: size and all 22 calls are those of the debug build. Chosen for the match, not proven:
// the size of the table, and how the three parts of a color make the hash; sums would be as long.
t_color_count* t_palette_creator::find(t_pixel_24 const& color, bool add)
{
	int key = (color.red << 16) | (color.green << 8) | color.blue;
	int hash = (key ^ (key >> 8) ^ (key >> 16)) & (k_table_size - 1);
	int high = m_table[hash].size();
	int low = 0;

	while (true)
	{
		int middle = (low + high) >> 1;

		if (high <= low)
			break;

		t_color_count* current = m_table[hash][middle];

		if (((current->m_color[k_axis_red] << 16) | (current->m_color[k_axis_green] << 8) | current->m_color[k_axis_blue]) < key)
			low = middle + 1;
		else
			high = middle;
	}
	if (low >= m_table[hash].size() || m_table[hash][low]->m_color[k_axis_red] != color.red
	    || m_table[hash][low]->m_color[k_axis_green] != color.green || m_table[hash][low]->m_color[k_axis_blue] != color.blue)
	{
		if (!add)
			return NULL;

		t_color_count* entry = new t_color_count(color);

		m_colors.push_back(entry);
		m_table[hash].insert(m_table[hash].begin() + low, entry);
		return entry;
	}
	return m_table[hash][low];
}
