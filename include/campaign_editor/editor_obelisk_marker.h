// Where the thing lies that the obelisks of one color lead to, and how far around it the game may
// put it. Nobody sees it in the game.
#ifndef EDITOR_OBELISK_MARKER_H
#define EDITOR_OBELISK_MARKER_H

#include "editor_stationary_adv_object.h"

class t_editor_obelisk_marker : public t_editor_stationary_adv_object
{
public:
	t_editor_obelisk_marker(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_radius(0)
	{
	}
	t_editor_obelisk_marker(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_radius(0)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	unsigned short                               get_radius() const
	{
		return m_radius;
	}
	virtual bool read(std::streambuf& stream);
	void         set_radius(unsigned short radius)
	{
		m_radius = radius;
	}
	virtual bool write(std::streambuf& stream) const;

private:
	unsigned short m_radius;
}; // SIZE(t_editor_obelisk_marker, 0x1c)

#endif
