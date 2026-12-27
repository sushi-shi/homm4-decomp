// A sign of the editor's map with its text, or an ocean bottle.
#ifndef EDITOR_SIGN_H
#define EDITOR_SIGN_H

#include "editor_stationary_adv_object.h"

class t_editor_sign : public t_editor_stationary_adv_object
{
public:
	t_editor_sign(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_sign(t_resource_cache<t_adv_object_model> const& model)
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

	// Empty for a random text.
	std::string const& get_text() const
	{
		return m_text;
	}
	void set_text(std::string const& text)
	{
		m_text = text;
	}

private:
	std::string m_text;
};

#endif
