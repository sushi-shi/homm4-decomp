#include "precompiled.h"

#include "editor_adv_spell_artifact.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_adv_spell_artifact> const k_scroll_registration(k_adv_object_artifact,
                                                                                                k_artifact_scroll);
	t_editor_adv_object_type_registration<t_editor_adv_spell_artifact> const k_parchment_registration(k_adv_object_artifact,
                                                                                                   k_artifact_parchment);
}

void t_editor_adv_spell_artifact::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_adv_artifact::accept(visitor);
}

void t_editor_adv_spell_artifact::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_adv_artifact::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_adv_spell_artifact::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_adv_spell_artifact(*this));
}

std::string t_editor_adv_spell_artifact::get_name() const
{
	std::string name = t_editor_adv_artifact::get_name();

	return replace_keywords(name, "%spell_name", get_spell_name(get_spell()));
}

bool t_editor_adv_spell_artifact::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		m_spell = t_spell(get<i32>(stream));
		return true;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
}

bool t_editor_adv_spell_artifact::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		put<i32>(stream, m_spell);
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}
