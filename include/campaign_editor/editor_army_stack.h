// One of the seven stacks of an army on the editor's map: creatures or a hero. Both may carry
// artifacts.
#ifndef EDITOR_ARMY_STACK_H
#define EDITOR_ARMY_STACK_H

#include <iosfwd>
#include <memory>
#include <streambuf>
#include <vector>

#include "fixed_ints.h"
#include "editor_artifact.h"
#include "shared_ptr.h"

class t_editor_army_stack_visitor;

class t_editor_army_stack
{
public:
	typedef std::vector<t_shared_ptr<t_editor_artifact> > t_artifact_vector;

	t_editor_army_stack()
	{
	}
	t_editor_army_stack(t_editor_army_stack const& other);
	virtual ~t_editor_army_stack();

	virtual void                               accept(t_editor_army_stack_visitor& visitor) = 0;
	virtual void                               accept(t_editor_army_stack_visitor& visitor) const = 0;
	virtual std::unique_ptr<t_editor_army_stack> clone() const = 0;
	virtual void                               export_text(std::ostream& stream) const = 0;
	virtual bool                               has_text() const = 0;
	virtual void                               import_text(std::istream& stream) = 0;

	t_editor_artifact const& get_artifact(i32 index) const
	{
		return *m_artifacts[index];
	}
	i32 get_artifact_count() const
	{
		return m_artifacts.size();
	}
	t_artifact_vector const& get_artifacts() const
	{
		return m_artifacts;
	}
	void set_artifacts(t_artifact_vector const& artifacts); // takes copies

	bool read(std::streambuf& stream);
	void swap(t_editor_army_stack& other)
	{
		m_artifacts.swap(other.m_artifacts);
	}
	bool write(std::streambuf& stream) const;

private:
	t_editor_army_stack& operator=(t_editor_army_stack const&);

	t_artifact_vector m_artifacts;
};

// Whether both carry the same artifacts in the same order.
bool operator==(t_editor_army_stack const& left, t_editor_army_stack const& right);

#endif
