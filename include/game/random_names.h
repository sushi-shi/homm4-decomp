// The names that towns, gateways and the like can get.
#ifndef RANDOM_NAMES_H
#define RANDOM_NAMES_H

class t_qualified_adv_object_type;
class t_string_vector;

t_string_vector const& get_random_name_list(int index);
int                    get_random_name_list_index(t_qualified_adv_object_type const& type); // -1 if there is no list

#endif
