// An artifact that lies on the editor's map.
#ifndef EDITOR_ADV_ARTIFACT_H
#define EDITOR_ADV_ARTIFACT_H

#include "adv_object_model.h"
#include "artifact_type.h"
#include "editor_stationary_adv_object.h"

class t_editor_adv_artifact : public t_editor_stationary_adv_object
{
public:
	t_editor_adv_artifact(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_adv_artifact(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	t_artifact_type                              get_artifact_type() const
	{
		return t_artifact_type(get_model().get_qualified_type().major_subtype());
	}
	virtual std::string get_name() const;
}; // SIZE(t_editor_adv_artifact, 0x18)

#endif
