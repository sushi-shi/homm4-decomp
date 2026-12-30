#include "precompiled.h"

#include "artifact_icon.h"

#include "artifact_properties.h"
#include "bitmap_layer_cache_window.h"
#include "format_string.h"

VA(0x0054e5f0, 0x136)
t_artifact_icon::t_artifact_icon(t_artifact const& artifact, t_screen_point const& point, t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x + k_artifact_icon_size, point.y + k_artifact_icon_size),
	           k_transparent, parent)
{
	create_image();
	set_artifact(artifact);
}

VA(0x0054e8c0, 0x212)
t_artifact_icon::t_artifact_icon(t_screen_point const& point, t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x + k_artifact_icon_size, point.y + k_artifact_icon_size),
	           k_transparent, parent)
{
	create_image();
	set_artifact(t_artifact());
}

void t_artifact_icon::create_image()
{
	m_window = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), this, true);
}

VA(0x0054eae0, 0x4bd)
void t_artifact_icon::set_artifact(t_artifact const& artifact)
{
	m_artifact = artifact;
	if (artifact.get_icon() == k_artifact_none)
	{
		m_window->set_bitmap(t_cached_ptr<t_bitmap_layer>(), true);
		m_window->set_help_balloon_text("");
		m_window->set_right_click_text("");
		set_help_balloon_text("");
		set_right_click_text("");
	}
	else
	{
		t_cached_ptr<t_bitmap_layer> icon;

		icon = ::get_icon(m_artifact.get_icon());
		m_window->set_bitmap(icon, true);
		m_window->set_help_balloon_text(m_artifact.get_name(false));

		std::string text;

		text = format_string("%s: %s", m_artifact.get_name(false).c_str(), m_artifact.get_help_text().c_str());
		m_window->set_right_click_text(text);
		set_help_balloon_text(m_artifact.get_name(false));
		set_right_click_text(m_artifact.get_help_text());
	}
}
