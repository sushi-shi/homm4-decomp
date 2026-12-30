// The picture of an artifact, with the artifact's help.
#ifndef ARTIFACT_ICON_H
#define ARTIFACT_ICON_H

#include "artifact.h"
#include "window.h"

class t_bitmap_layer_cache_window;

int const k_artifact_icon_size = 44; // both ways, in pixels

class t_artifact_icon : public t_window
{
public:
	t_artifact_icon(t_screen_point const& point, t_window* parent); // shows no artifact
	t_artifact_icon(t_artifact const& artifact, t_screen_point const& point, t_window* parent);

	void set_artifact(t_artifact const& artifact);

protected:
	void create_image();

	t_artifact                   m_artifact;
	t_bitmap_layer_cache_window* m_window;
}; // SIZE(t_artifact_icon, 0x124)

#endif
