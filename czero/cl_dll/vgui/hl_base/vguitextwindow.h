#ifndef VGUITEXTWINDOW_H
#define VGUITEXTWINDOW_H

#include "vgui_controls/Frame.h"

namespace vgui2 { class TextEntry; class Button; }

class CVGUITextWindow : public vgui2::Frame
{
	vgui2::TextEntry *m_pMessage;
	vgui2::Button *m_pOK;

public:
	CVGUITextWindow(vgui2::Panel *);
	virtual ~CVGUITextWindow( void );
	void Activate(const char *, const char *);
	void Activate(const wchar_t *, const wchar_t *);

private:
	virtual void OnCommand(const char *);
};

#endif // VGUITEXTWINDOW_H
