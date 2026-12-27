// A lighthouse of the editor's map.
#ifndef EDITOR_LIGHTHOUSE_H
#define EDITOR_LIGHTHOUSE_H

#include "editor_ownable_scriptable_stationary_adv_object.h"

class t_editor_lighthouse : public t_editor_ownable_scriptable_stationary_adv_object
{
public:
	t_editor_lighthouse(std::string const& model_name)
		: t_editor_ownable_scriptable_stationary_adv_object(model_name)
	{
	}
	t_editor_lighthouse(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_ownable_scriptable_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;
}; // SIZE(t_editor_lighthouse, 0x34)

#endif
