// An event of the editor's map that happens at one moment: beside its script it gives or takes
// materials and shows a message.
//
// Evidence: the class is in the type information; the names of the members are ours. That the copy
// constructor and the comparison were written out, with the members and not their getters, follows from
// what the compiler copied in the events of armies and heroes.
#ifndef EDITOR_DISCRETE_EVENT_H
#define EDITOR_DISCRETE_EVENT_H

#include <algorithm>
#include <string>

#include "editor_script_event.h"
#include "material.h"
#include "static_vector.h"

struct t_material_range
{
	int minimum;
	int maximum;
};

// How much of a material an event may take or give.
t_material_range get_material_range(t_material material);

class t_editor_discrete_event : public t_editor_script_event
{
public:
	typedef t_typed_import_text_error<t_editor_discrete_event, t_editor_script_event::t_import_error> t_import_error;
	typedef t_static_vector<int, k_material_count>                                                    t_materials;

	t_editor_discrete_event()
		: m_materials(0)
	{
	}
	t_editor_discrete_event(std::streambuf& stream, int version);
	t_editor_discrete_event(t_editor_discrete_event const& other)
		: t_editor_script_event(other), m_message(other.m_message), m_materials(other.m_materials)
	{
	}

	void               export_text(std::ostream& stream) const;
	t_materials& get_materials()
	{
		return m_materials;
	}
	t_materials const& get_materials() const
	{
		return m_materials;
	}
	std::string const& get_message() const
	{
		return m_message;
	}
	bool has_text() const;
	void import_text(std::istream& stream);
	bool read(std::streambuf& stream, int version);
	void set_materials(t_materials const& materials)
	{
		m_materials = materials;
	}
	void set_message(std::string const& message)
	{
		m_message = message;
	}
	void swap(t_editor_discrete_event& other)
	{
		t_editor_script_event::swap(other);
		m_message.swap(other.m_message);
		std::swap_ranges(m_materials.begin(), m_materials.end(), other.m_materials.begin());
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_discrete_event const& left, t_editor_discrete_event const& right);

private:
	std::string m_message;
	t_materials m_materials;
}; // SIZE(t_editor_discrete_event, 0x30)

inline bool operator==(t_editor_discrete_event const& left, t_editor_discrete_event const& right)
{
	return static_cast<t_editor_script_event const&>(left) == static_cast<t_editor_script_event const&>(right)
	    && left.m_message == right.m_message
	    && left.m_materials == right.m_materials;
}

#endif
