#ifndef GAMEUI_CONTENTCONTROLDIALOG_H
#define GAMEUI_CONTENTCONTROLDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"
namespace vgui2 { class Label; class Button; class TextEntry; }

class CContentControlDialog : public CTaskFrame
{
protected:
	enum 
	{
		MAX_GORE_PW = 64,
	};
	char m_szGorePW[64];
	bool m_bDefaultPassword;
	vgui2::Label * m_pStatus;
	vgui2::Button * m_pOK;
	vgui2::TextEntry * m_pPassword;
	vgui2::Label * m_pPasswordLabel;
	vgui2::Label * m_pPassword2Label;
	vgui2::TextEntry * m_pPassword2;
	vgui2::Label * m_pExplain;
public:
	CContentControlDialog( vgui2::Panel * arg1 );
	virtual ~CContentControlDialog(  );
	virtual void OnCommand( const char * arg1 );
	virtual void OnClose(  );
	virtual void Activate(  );
	void ResetPassword(  );
	void ApplyPassword(  );
	bool IsPasswordEnabledInDialog(  );
	bool IsPasswordEnabled() { return m_szGorePW[0] != 0; }
protected:
	void WriteToken( const char * arg1 );
	bool CheckPassword( const char * arg1, const char * arg2, bool arg3 );
	char * BinPrintf( unsigned char * arg1, int arg2 );
	void UpdateContentControlStatus(  );
	void Explain( const char * arg1, ... );
	void HashPassword( const char * arg1, char * arg2 );
	bool EnablePassword( const char * arg1 );
	bool DisablePassword( const char * arg1 );
};

#endif // GAMEUI_CONTENTCONTROLDIALOG_H
