// Something that has to know what happens to the adventure frame, such as a dialog that closes when a turn ends.
//
// Evidence: partial, from the constructor (0x004ca8f0) and the function table (0x00979aa4).
#ifndef ADVENTURE_FRAME_LISTENER_H
#define ADVENTURE_FRAME_LISTENER_H

class t_adventure_frame;

class t_adventure_frame_listener
{
public:
	explicit t_adventure_frame_listener(t_adventure_frame* frame);
	virtual ~t_adventure_frame_listener();

	t_adventure_frame* get_frame() const
	{
		return m_frame;
	}
	void stop_listening(); // takes itself off the list of the frame

	virtual void close_dialog()
	{
	}
	virtual void on_frame_closed();
	virtual void on_armies_changed()
	{
	}
	virtual void on_materials_changed()
	{
	}
	virtual void on_towns_changed()
	{
	}

protected:
	t_adventure_frame* m_frame; // 0 after the frame has closed
};

#endif
