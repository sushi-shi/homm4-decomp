// What starts a script on the editor's map. The derived classes say when.
#ifndef EDITOR_SCRIPT_EVENT_H
#define EDITOR_SCRIPT_EVENT_H

#include <exception>
#include <iosfwd>
#include <memory>
#include <streambuf>

#include "fixed_ints.h"
#include "editor_script_action.h"
#include "polymorphic_copy_on_write_ptr.h"
#include "string_import_export.h"

class t_editor_script_event
{
public:
	class t_read_failure : public std::exception
	{
	public:
		virtual char const* what() const noexcept;
	};
	typedef t_typed_import_text_error<t_editor_script_event, t_import_text_error> t_import_error;

	t_editor_script_event();
	t_editor_script_event(std::streambuf& stream, i32 version);
	t_editor_script_event(t_editor_script_event const& other);
	~t_editor_script_event();

	void                          export_text(std::ostream& stream) const;
	t_editor_script_action const& get_script() const
	{
		return *m_script;
	}
	bool has_text() const;
	void import_text(std::istream& stream);
	void set_script(std::unique_ptr<t_editor_script_action> script);
	void swap(t_editor_script_event& other)
	{
		m_script.swap(other.m_script);
	}
	bool write(std::streambuf& stream) const;

private:
	t_polymorphic_copy_on_write_ptr<t_editor_script_action> m_script;
};

bool operator==(t_editor_script_event const& left, t_editor_script_event const& right);
// In older town records a clear presence flag leaves the event alone and
// succeeds. A set flag must be followed by a readable script.
bool read_old_script_event(std::streambuf& stream, t_editor_script_event& event);

#endif
