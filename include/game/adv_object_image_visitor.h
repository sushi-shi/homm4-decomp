// Tells the kinds of images of objects on the adventure map apart.
#ifndef ADV_OBJECT_IMAGE_VISITOR_H
#define ADV_OBJECT_IMAGE_VISITOR_H

class t_overlay_adv_object_image_24;
class t_overlay_adv_object_image;
class t_underlay_adv_object_image_24;
class t_underlay_adv_object_image;

template <class t_overlay_image, class t_underlay_image> class t_adv_object_image_visitor_base
{
public:
	virtual ~t_adv_object_image_visitor_base();

	virtual void visit(t_overlay_image& image);
	virtual void visit(t_overlay_image const& image);
	virtual void visit(t_underlay_image& image);
	virtual void visit(t_underlay_image const& image);
};

template <class t_overlay_image, class t_underlay_image>
t_adv_object_image_visitor_base<t_overlay_image, t_underlay_image>::~t_adv_object_image_visitor_base()
{
}

template <class t_overlay_image, class t_underlay_image>
void t_adv_object_image_visitor_base<t_overlay_image, t_underlay_image>::visit(t_overlay_image& image)
{
}

template <class t_overlay_image, class t_underlay_image>
void t_adv_object_image_visitor_base<t_overlay_image, t_underlay_image>::visit(t_overlay_image const& image)
{
}

template <class t_overlay_image, class t_underlay_image>
void t_adv_object_image_visitor_base<t_overlay_image, t_underlay_image>::visit(t_underlay_image& image)
{
}

template <class t_overlay_image, class t_underlay_image>
void t_adv_object_image_visitor_base<t_overlay_image, t_underlay_image>::visit(t_underlay_image const& image)
{
}

class t_adv_object_image_visitor_24
	: public t_adv_object_image_visitor_base<t_overlay_adv_object_image_24, t_underlay_adv_object_image_24>
{
};

class t_adv_object_image_visitor
	: public t_adv_object_image_visitor_base<t_overlay_adv_object_image, t_underlay_adv_object_image>
{
};

#endif
