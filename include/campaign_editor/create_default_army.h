// Makes the army that a model of an actor stands for: one creature, a ship or a hero.
//
// Evidence: the name of the file stands in the type information of the classes in its source. The
// name of the function is ours, after the file.
#ifndef CREATE_DEFAULT_ARMY_H
#define CREATE_DEFAULT_ARMY_H

#include <memory>
#include <string>

class t_editor_army;

std::auto_ptr<t_editor_army> create_default_army(std::string const& model_name);

#endif
