// The artifacts that the maker of a map gives to heroes, creatures and scripts.
//
// Evidence: t_editor_artifact, t_editor_simple_artifact, t_editor_spell_artifact and the visitor
// are in the type information. The names of the members and of the functions are ours.
#ifndef EDITOR_ARTIFACT_H
#define EDITOR_ARTIFACT_H

#include <memory>
#include <streambuf>
#include <string>

#include "artifact_type.h"
#include "spell.h"

class t_editor_simple_artifact;
class t_editor_spell_artifact;

class t_editor_artifact_visitor
{
public:
	virtual void visit(t_editor_simple_artifact& artifact)
	{
		visit(static_cast<t_editor_simple_artifact const&>(artifact));
	}
	virtual void visit(t_editor_simple_artifact const& artifact)
	{
	}
	virtual void visit(t_editor_spell_artifact& artifact)
	{
		visit(static_cast<t_editor_spell_artifact const&>(artifact));
	}
	virtual void visit(t_editor_spell_artifact const& artifact)
	{
	}

protected:
	~t_editor_artifact_visitor()
	{
	}
}; // SIZE(t_editor_artifact_visitor, 0x4)

class t_editor_artifact
{
public:
	virtual ~t_editor_artifact()
	{
	}

	virtual void                             accept(t_editor_artifact_visitor& visitor) = 0;
	virtual void                             accept(t_editor_artifact_visitor& visitor) const = 0;
	virtual std::auto_ptr<t_editor_artifact> clone() const = 0;
	virtual std::string                      get_name() const = 0;
	virtual t_artifact_type                  get_type() const = 0;
	virtual bool                             read(std::streambuf& stream) = 0; // what follows the type
	virtual bool                             write(std::streambuf& stream) const = 0;
}; // SIZE(t_editor_artifact, 0x4)

class t_editor_simple_artifact : public t_editor_artifact
{
public:
	virtual void        accept(t_editor_artifact_visitor& visitor);
	virtual void        accept(t_editor_artifact_visitor& visitor) const;
	virtual std::string get_name() const;
	virtual bool        read(std::streambuf& stream);
	virtual bool        write(std::streambuf& stream) const;
}; // SIZE(t_editor_simple_artifact, 0x4)

// A scroll or a parchment.
class t_editor_spell_artifact : public t_editor_artifact
{
public:
	t_editor_spell_artifact()
		: m_spell(k_spell_bless)
	{
	}

	virtual void        accept(t_editor_artifact_visitor& visitor);
	virtual void        accept(t_editor_artifact_visitor& visitor) const;
	virtual std::string get_name() const;
	t_spell             get_spell() const
	{
		return m_spell;
	}
	virtual bool read(std::streambuf& stream);
	void         set_spell(t_spell spell)
	{
		m_spell = spell;
	}
	virtual bool write(std::streambuf& stream) const;

private:
	t_spell m_spell;
}; // SIZE(t_editor_spell_artifact, 0x8)

std::auto_ptr<t_editor_artifact> create_artifact(t_artifact_type type);
std::auto_ptr<t_editor_artifact> read_artifact(std::streambuf& stream); // empty on a read failure or bad type
bool                             write_artifact(std::streambuf& stream, t_editor_artifact const& artifact);
bool                             operator==(t_editor_artifact const& left, t_editor_artifact const& right);

inline bool operator!=(t_editor_artifact const& left, t_editor_artifact const& right)
{
	return !(left == right);
}

#endif
