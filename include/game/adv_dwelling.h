// A dwelling of creatures on the adventure map.
//
// Evidence: only what the players and the dialog for the caravans use is described.
#ifndef ADV_DWELLING_H
#define ADV_DWELLING_H

#include "creature_array.h"
#include "owned_scriptable_adv_object.h"

class t_adventure_frame;
class t_window;

class t_adv_dwelling : public t_owned_scriptable_adv_object, public t_creature_array
{
public:
	int get_creature_count() const
	{
		return m_population / k_population_unit;
	}
	void run_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_array& army);

private:
	enum
	{
		k_population_unit = 14 // the growth of half a day is a whole number
	};

	int m_population;
};

#endif
