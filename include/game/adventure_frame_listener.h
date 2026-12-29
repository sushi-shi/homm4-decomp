// Something that has to know what happens to the adventure frame, such as a dialog that closes when
// the time of the player is over. The frame calls the virtual functions; all but on_frame_closed do
// nothing here.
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

	virtual void close_dialog(); // the time is up, or a message of another player has to be shown
	virtual void on_frame_closed();
	virtual void on_armies_changed();
	virtual void on_materials_changed();
	virtual void on_towns_changed();

protected:
	t_adventure_frame* m_frame; // NULL after the frame has closed
}; // SIZE(t_adventure_frame_listener, 0x8)

#endif
