#ifndef GAMEUI_TEXTENTRYBOX_H
#define GAMEUI_TEXTENTRYBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/QueryBox.h"
namespace vgui2 { class TextEntry; }
class CCvarTextEntry;

class CTextEntryBox : public vgui2::QueryBox
{
protected:
	CCvarTextEntry * m_pCvarEntry;
	vgui2::TextEntry * m_pEntry;
public:
	CTextEntryBox( const char * arg1, const char * arg2, const char * arg3, bool arg4, vgui2::Panel * arg5 );
	virtual ~CTextEntryBox(  );
	virtual void PerformLayout(  );
	virtual void ShowWindow( vgui2::Frame * arg1 );
protected:
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
	virtual void OnCommand( const char * arg1 );
};

#endif // GAMEUI_TEXTENTRYBOX_H
