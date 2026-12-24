// The cells that an object of a certain size covers in combat.
//
// Evidence: partial. set_influence (0x005F1CC0) runs over the cells of the square, row after row.
#ifndef COMBAT_FOOTPRINT_H
#define COMBAT_FOOTPRINT_H

class t_combat_footprint
{
public:
	bool const* operator[](int row) const
	{
		return m_cells + row * m_size;
	}
	int get_size() const
	{
		return m_size;
	}

private:
	int   m_size;
	int   m_unknown_4;
	bool* m_cells;
};

#endif
