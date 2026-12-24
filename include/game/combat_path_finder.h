// Finds the ways of a creature over the battlefield.
//
// Evidence: partial. The destructor 0x005FBDC0 and get_path_finder (0x005F7AD0, which knows the size 0x54) show where the queue
// and the map stand, initialize (0x0060CC00) shows the flag and the creature.
#ifndef COMBAT_PATH_FINDER_H
#define COMBAT_PATH_FINDER_H

#include <queue>

#include "isometric_map.h"

class t_combat_creature;

struct t_combat_path_data
{
	unsigned char m_unknown_00[0x1c];
};

struct t_combat_path_point
{
	unsigned char m_unknown_00[0x24];
};

bool operator<(t_combat_path_point const& left, t_combat_path_point const& right);

class t_combat_path_map : public t_isometric_map<t_combat_path_data>
{
public:
	t_combat_path_map(int footprint_size);

protected:
	int m_footprint_size;
};

class t_combat_path_queue : public std::priority_queue<t_combat_path_point>
{
};

class t_combat_path_finder_base
{
public:
	t_combat_path_finder_base(int footprint_size);

protected:
	virtual void generate_paths() = 0;

	bool                m_is_initialized;
	t_combat_path_queue m_queue;
	t_combat_path_map   m_map;
};

class t_combat_path_finder : public t_combat_path_finder_base
{
public:
	t_combat_path_finder(t_combat_creature const& creature, bool unknown);

protected:
	virtual void generate_paths();

	t_combat_creature const* m_creature;
	bool                     m_unknown_50;
	bool                     m_unknown_51;
};

#endif
