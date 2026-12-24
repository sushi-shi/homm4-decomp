// The texts of the objects of the adventure map.
//
// Evidence: the debug map has the functions.
#ifndef ADV_OBJECT_STRINGS_H
#define ADV_OBJECT_STRINGS_H

#include <string>

class t_qualified_adv_object_type;

// The name of the kind of object.
std::string get_name(t_qualified_adv_object_type const& type);
std::string get_string(t_qualified_adv_object_type const& type, std::string keyword);

#endif
