#ifndef CLIENTMOTD_H
#define CLIENTMOTD_H

#include "vgui_controls/Frame.h"

namespace vgui2 { class HTML; class Button; }

class CClientMOTD : public vgui2::Frame
{
	vgui2::HTML *m_pMessage;
	vgui2::Button *m_pOK;
	bool m_bFileWritten;
	// The original viewport includes the engine path limit before this header.
	// Its allocation is 4384 bytes. The MOTD unit records a 260-byte path.
#ifdef MAX_PATH
	char m_szTempFileName[MAX_PATH];
#else
	char m_szTempFileName[260];
#endif

public:
	CClientMOTD(vgui2::Panel *);
	virtual ~CClientMOTD( void );
	virtual void Activate(const char *, const char *);
	virtual void Activate(const wchar_t *, const wchar_t *);

protected:
	virtual void OnCommand(const char *);
	virtual void OnKeyCodeTyped(vgui2::KeyCode);
	bool IsURL(const char *);

private:
	void SetLabelText(const char *, const wchar_t *);
};

#endif // CLIENTMOTD_H
