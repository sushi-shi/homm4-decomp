// The texts of the objects of the adventure map.
//
// Evidence: only what the towns use is described. The debug map has the function.
#ifndef ADV_OBJECT_STRINGS_H
#define ADV_OBJECT_STRINGS_H

#include <string>

class t_qualified_adv_object_type;

std::string get_string(t_qualified_adv_object_type const& type, std::string keyword);

#endif
