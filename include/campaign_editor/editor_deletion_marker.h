// A marker of the editor's map: a script can take away everything that stands on the markers of
// one name.
#ifndef EDITOR_DELETION_MARKER_H
#define EDITOR_DELETION_MARKER_H

#include "editor_stationary_adv_object.h"

class t_editor_deletion_marker : public t_editor_stationary_adv_object
{
public:
	t_editor_deletion_marker(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_deletion_marker(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

	// The name that a script calls it by.
	std::string const& get_marker_name() const
	{
		return m_marker_name;
	}
	void set_marker_name(std::string const& name)
	{
		m_marker_name = name;
	}

private:
	std::string m_marker_name;
}; // SIZE(t_editor_deletion_marker, 0x28)

#endif
