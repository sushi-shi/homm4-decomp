#include "stdafx.h"

#include "editor_army_stack.h"

#include "editor_army_stack_visitor.h"
#include "streambuf_operators.h"

static t_editor_army_stack::t_artifact_vector copy(t_editor_army_stack::t_artifact_vector const& artifacts);

void t_editor_army_stack_visitor::visit(t_editor_creature_stack& stack)
{
	visit(static_cast<t_editor_creature_stack const&>(stack));
}

void t_editor_army_stack_visitor::visit(t_editor_creature_stack const& stack)
{
}

void t_editor_army_stack_visitor::visit(t_editor_hero& hero)
{
	visit(static_cast<t_editor_hero const&>(hero));
}

void t_editor_army_stack_visitor::visit(t_editor_hero const& hero)
{
}

VA(0x00562450, 0xb4)
t_editor_army_stack::t_editor_army_stack(t_editor_army_stack const& other)
{
	copy(other.m_artifacts).swap(m_artifacts);
}

VA(0x00562530, 0x65)
t_editor_army_stack::~t_editor_army_stack()
{
}

VA(0x005625a0, 0x91)
void t_editor_army_stack::set_artifacts(t_artifact_vector const& artifacts)
{
	copy(artifacts).swap(m_artifacts);
}

VA(0x00562640, 0x264)
bool t_editor_army_stack::read(std::streambuf& stream)
{
	t_artifact_vector artifacts;

	try
	{
		int count = get<unsigned short>(stream);

		artifacts.reserve(count);
		while (count > 0)
		{
			std::auto_ptr<t_editor_artifact> artifact = read_artifact(stream);

			if (artifact.get() == NULL)
				return false;
			artifacts.push_back(artifact);
			--count;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_artifacts.swap(artifacts);
	return true;
}

VA(0x005628b0, 0xcb)
bool t_editor_army_stack::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, m_artifacts.size());

		t_artifact_vector::const_iterator const end = m_artifacts.end();

		for (t_artifact_vector::const_iterator artifact = m_artifacts.begin(); artifact != end; ++artifact)
			if (!write_artifact(stream, **artifact))
				return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00562980, 0x23c)
static t_editor_army_stack::t_artifact_vector copy(t_editor_army_stack::t_artifact_vector const& artifacts)
{
	t_editor_army_stack::t_artifact_vector result;

	result.reserve(artifacts.size());

	t_editor_army_stack::t_artifact_vector::const_iterator const end = artifacts.end();

	for (t_editor_army_stack::t_artifact_vector::const_iterator artifact = artifacts.begin(); artifact != end; ++artifact)
		result.push_back((*artifact)->clone());
	return result;
}

VA(0x00562bc0, 0x7c)
bool operator==(t_editor_army_stack const& left, t_editor_army_stack const& right)
{
	t_editor_army_stack::t_artifact_vector const& left_artifacts = left.get_artifacts();
	t_editor_army_stack::t_artifact_vector const& right_artifacts = right.get_artifacts();

	if (left_artifacts.size() != right_artifacts.size())
		return false;

	t_editor_army_stack::t_artifact_vector::const_iterator const end = left_artifacts.end();
	t_editor_army_stack::t_artifact_vector::const_iterator       other = right_artifacts.begin();

	for (t_editor_army_stack::t_artifact_vector::const_iterator artifact = left_artifacts.begin(); artifact != end; ++artifact, ++other)
		if (!(**artifact == **other))
			return false;
	return true;
}
