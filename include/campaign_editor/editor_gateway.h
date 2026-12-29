// A gateway or a teleporter of the editor's map, with the name that its maker gave it.
#ifndef EDITOR_GATEWAY_H
#define EDITOR_GATEWAY_H

#include "editor_stationary_adv_object.h"

class t_editor_gateway : public t_editor_stationary_adv_object
{
public:
	t_editor_gateway(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_gateway(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

	// The name that the map's maker gave it; empty for a random one.
	std::string const& get_custom_name() const
	{
		return m_custom_name;
	}
	void set_custom_name(std::string const& name)
	{
		m_custom_name = name;
	}

private:
	std::string m_custom_name;
}; // SIZE(t_editor_gateway, 0x28)

#endif
