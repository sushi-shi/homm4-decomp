// Makes the objects of the adventure map from the names of their models.
//
// Evidence: only what the units matched so far need is described. The debug map has the names of the functions.
#ifndef OBJECT_REGISTRATION_H
#define OBJECT_REGISTRATION_H

#include <string>

class t_qualified_adv_object_type;
class t_stationary_adventure_object;

t_stationary_adventure_object* create_adv_object(std::string const& model_name);
t_stationary_adventure_object* create_adv_object(std::string const& model_name, t_qualified_adv_object_type const& type);

#endif
