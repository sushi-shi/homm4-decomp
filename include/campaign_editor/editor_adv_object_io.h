// Reads and writes any object of the editor's map: the name of its model tells the class.
#ifndef EDITOR_ADV_OBJECT_IO_H
#define EDITOR_ADV_OBJECT_IO_H

#include <memory>
#include <set>
#include <streambuf>
#include <utility>

#include "fixed_ints.h"
#include "adv_object_type.h"
#include "bad_type_dialog.h"

class t_editor_adv_object;

// The versions of the record of an object, which write_editor_adv_object writes. Maps and palettes
// have their own.
i32 const k_original_object_version = 0;
i32 const k_object_version_with_data = 1;
i32 const k_object_version_with_army_data = 2;
i32 const k_object_version_with_qualified_type = 3;
i32 const k_adv_object_version = k_object_version_with_qualified_type;

// The type that a model has now, and the one that an object with that model was stored under. The
// set has those that the user wants to change without another question.
class t_adv_object_type_change_set : public std::set<std::pair<t_qualified_adv_object_type, t_qualified_adv_object_type> >
{
};

// Null for an object that cannot be read, or that the user does not want under its new type.
std::unique_ptr<t_editor_adv_object> read_editor_adv_object(std::streambuf& stream, t_adv_object_source source, i32 version);
std::unique_ptr<t_editor_adv_object> read_editor_adv_object(std::streambuf& stream, t_adv_object_source source, i32 version,
                                                            t_adv_object_type_change_set& accepted_changes);
bool                               write_editor_adv_object(std::streambuf& stream, t_editor_adv_object const& object);

#endif
