#include <VGUI_ToggleButton.h>
#include <VGUI_ButtonController.h>
#include <VGUI_InputSignal.h>
#include <VGUI_MouseCode.h>
#include <VGUI_KeyCode.h>

using namespace vgui;

namespace
{
class FooDefaultToggleButtonController : public ButtonController, public InputSignal
{
public:
	FooDefaultToggleButtonController( ToggleButton *button )
	{
		_button = button;
	}
	virtual void addSignals( Button *button )
	{
		button->addInputSignal( this );
	}
	virtual void removeSignals( Button *button )
	{
		button->removeInputSignal( this );
	}
	virtual void cursorMoved( int x, int y, Panel *panel ) {}
	virtual void cursorEntered( Panel * ) {}
	virtual void cursorExited( Panel * ) {}
	virtual void mousePressed( MouseCode code, Panel *panel )
	{
		_button->setSelected( !_button->isSelected() );
		_button->fireActionSignal();
		_button->repaint();
	}
	virtual void mouseDoublePressed( MouseCode, Panel * ) {}
	virtual void mouseReleased( MouseCode, Panel * ) {}
	virtual void mouseWheeled( int delta, Panel *panel ) {}
	virtual void keyPressed( KeyCode, Panel * ) {}
	virtual void keyTyped( KeyCode, Panel * ) {}
	virtual void keyReleased( KeyCode code, Panel *panel ) {}
	virtual void keyFocusTicked( Panel *panel ) {}

protected:
	ToggleButton *_button;
};
} // namespace

ToggleButton::ToggleButton( const char *text, int x, int y, int wide, int tall ) : Button( text, x, y, wide, tall )
{
	setButtonController( new FooDefaultToggleButtonController( this ) );
}

ToggleButton::ToggleButton( const char *text, int x, int y ) : Button( text, x, y )
{
	setButtonController( new FooDefaultToggleButtonController( this ) );
}
