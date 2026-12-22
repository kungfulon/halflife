#ifndef CLIENTMOTD_H
#define CLIENTMOTD_H

#include "vgui_controls/Frame.h"

namespace vgui2 { class HTML; class Label; }

class CClientMOTD : public vgui2::Frame
{
	vgui2::HTML *m_pMessage;
	vgui2::Label *m_pServerName;
	bool m_bFileWritten;
	char m_szTempFileName[4096];
	int m_iScoreBoardKey;

public:
	CClientMOTD(vgui2::Panel *);
	virtual ~CClientMOTD( void );
	virtual void Activate(const char *, const char *);
	virtual void Activate(const wchar_t *, const wchar_t *);

protected:
	virtual void OnCommand(const char *);
	virtual void OnKeyCodeTyped(vgui2::KeyCode);
	virtual bool IsURL(const char *);

private:
	void SetLabelText(const char *, const wchar_t *);
};

#endif // CLIENTMOTD_H
