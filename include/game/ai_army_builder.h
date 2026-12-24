// How the computer player deals out the creatures of two armies.
//
// Evidence: adventure_ai has the bodies, and t_army::do_charm (0x00521780) builds two of them and calls the public functions;
// so the class stands in a header. The name of the header is ours.
#ifndef AI_ARMY_BUILDER_H
#define AI_ARMY_BUILDER_H

#include <bitset>
#include <vector>

#include "adventure_ai.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_stack.h"

// Divides the creatures of two armies so that the stronger one becomes as strong as it can. It works with copies.
class t_ai_army_builder
{
public:
	// If the first army is preferred, it gets the best creatures even if it is the weaker one.
	t_ai_army_builder(t_adventure_ai const& ai, t_creature_array const& army, t_creature_array const& other,
	                  bool prefers_first);

	void build_armies(t_creature_array& army, t_creature_array& other);
	bool cannot_change() const
	{
		return m_cannot_change;
	}
	bool is_target_stronger() const // the first army gets the best creatures
	{
		return m_is_target_stronger;
	}
	float shuffle_armies(); // returns what the stronger army gains

protected:
	void add_army(t_creature_array const& army);
	void add_creature(t_creature_stack const& stack);
	void build_initial_armies(t_creature_array const& army, t_creature_array const& other);
	bool find_best_swap(int& weak_index, int& strong_index);
	void init(t_creature_array const& army, t_creature_array const& other);
	bool merge_with_existing_data(t_creature_stack const& stack);
	void transfer_armies(t_creature_array const& army, t_creature_array const& other);

private:
	typedef std::vector<t_counted_ptr<t_creature_stack> > t_creature_list;

	t_adventure_ai const&                 m_ai;
	bool                                  m_cannot_change;
	t_creature_list                       m_creatures; // of both armies, the best first
	bool                                  m_prefers_first;
	t_ai_army                             m_strong_army;
	std::bitset<t_creature_array::k_size> m_strong_locks;
	float                                 m_old_value; // of the stronger army
	t_ai_army                             m_weak_army;
	std::bitset<t_creature_array::k_size> m_weak_locks;
	bool                                  m_is_target_stronger;
};

#endif
