#include "precompiled.h"

#include "expansion_version.h"
#include "installed_expansion.h"

// Evidence: folded with t_adv_blacksmith_base::get_version. In the campaign editor it stands by
// itself between the initializers of underlay_adv_object_image and of the next unit, where the game
// has nothing but the initializer of a unit that no symbol names.
int get_installed_expansion()
{
	return k_winds_of_war;
}
