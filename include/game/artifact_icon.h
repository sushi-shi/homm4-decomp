// The picture of an artifact, with the artifact's help.
//
// Evidence: the constructors (0x0054e5f0, 0x0054e8c0) have the members.
#ifndef ARTIFACT_ICON_H
#define ARTIFACT_ICON_H

#include "artifact.h"
#include "window.h"

class t_bitmap_layer_cache_window;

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
};

#endif
