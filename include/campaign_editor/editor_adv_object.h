// What every object on the editor's map can do beside drawing itself: be visited by its class,
// name itself, read and write itself, and take part when the texts of a map are written out for
// translation and read back.
//
// Evidence: the eight entries at 0x73d9d8 include the two editor visits. The shared
// t_abstract_adv_object has its own table at 0x73d958, at offset 8 in the complete object.
// t_editor_ownable_scriptable_stationary_adv_object delegates the three text operations to
// its events. The member names are inferred.
#ifndef EDITOR_ADV_OBJECT_H
#define EDITOR_ADV_OBJECT_H

#include <iosfwd>
#include <string>

#include "abstract_adv_object.h"

class t_editor_adv_object_visitor;

class t_editor_adv_object : public virtual t_abstract_adv_object
{
public:
	using t_abstract_adv_object::accept;
	virtual void        accept(t_editor_adv_object_visitor& visitor);
	virtual void        accept(t_editor_adv_object_visitor& visitor) const;
	virtual void        export_text(std::ostream& stream) const;
	virtual std::string get_name() const = 0;
	virtual bool        has_text() const;
	virtual void        import_text(std::istream& stream);
	virtual bool        read(std::streambuf& stream);
	virtual bool        write(std::streambuf& stream) const;
}; // SIZE(t_editor_adv_object, 0xc)

#endif
