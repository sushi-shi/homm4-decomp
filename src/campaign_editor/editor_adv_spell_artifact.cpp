#include "stdafx.h"

#include "editor_adv_spell_artifact.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_adv_spell_artifact> const k_scroll_registration(k_adv_object_artifact,
	                                                                                               k_artifact_scroll);
	t_editor_adv_object_type_registration<t_editor_adv_spell_artifact> const k_parchment_registration(k_adv_object_artifact,
	                                                                                                  k_artifact_parchment);
}

VA(0x005445c0, 0x24)
void t_editor_adv_spell_artifact::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_adv_artifact::accept(visitor);
}

VA(0x005445f0, 0x24)
void t_editor_adv_spell_artifact::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_adv_artifact::accept(visitor);
}

VA(0x00544620, 0x12c)
std::auto_ptr<t_abstract_adv_object> t_editor_adv_spell_artifact::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_adv_spell_artifact(*this));
}

VA(0x00544750, 0x12a)
std::string t_editor_adv_spell_artifact::get_name() const
{
	std::string name = t_editor_adv_artifact::get_name();

	return replace_keywords(name, "%spell_name", get_spell_name(get_spell()));
}

VA(0x00544880, 0xe9)
bool t_editor_adv_spell_artifact::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version == 0)
			return true;
		if (version < 0 || version > k_version)
			return false;
		m_spell = t_spell(get<int>(stream));
		return true;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
}

VA(0x00544970, 0xc8)
bool t_editor_adv_spell_artifact::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<int>(stream, m_spell);
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}
