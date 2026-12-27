// A temple of the editor's map whose kind the game chooses, by the town it is tied to.
#ifndef EDITOR_RANDOM_TEMPLE_H
#define EDITOR_RANDOM_TEMPLE_H

#include "editor_linked_object.h"
#include "editor_stationary_adv_object.h"

class t_editor_random_temple : public t_editor_stationary_adv_object, public t_editor_linked_object
{
public:
	t_editor_random_temple(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_random_temple(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual std::string                          get_linked_object_name() const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_random_temple, 0x34)

#endif
