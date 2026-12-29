// The name that Visual C++ gives the class of a map object in its type information: "class t_editor_army". The original
// makes the numbers of an exported text from it, and other compilers have other names.
#ifndef EDITOR_CLASS_NAME_H
#define EDITOR_CLASS_NAME_H

class t_editor_adv_object;

namespace editor
{
	char const* class_name(t_editor_adv_object const& object);
}

#endif
