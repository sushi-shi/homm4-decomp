// The base of everything that stands on the adventure map.
//
// Evidence: the type information of the executable has the bases of all these classes and their places. Only the
// functions that the units matched so far use are declared.
#ifndef ADVENTURE_OBJECT_H
#define ADVENTURE_OBJECT_H

#include "adv_object_map_info.h"
#include "counted_object.h"

class t_abstract_adv_object
{
public:
	virtual ~t_abstract_adv_object(); // 30 more virtual functions follow
};

class t_adventure_object_memory_cache_refrence
{
public:
	virtual ~t_adventure_object_memory_cache_refrence();

private:
	char m_unknown_4[0xc];
};

class t_adventure_object : virtual public t_abstract_adv_object, virtual public t_adv_object_map_info,
                           public t_counted_object, public t_adventure_object_memory_cache_refrence
{
public:
	virtual ~t_adventure_object(); // 41 more virtual functions follow

private:
	char m_unknown_1c[0x24];
};

#endif
