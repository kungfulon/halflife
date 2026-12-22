#ifndef GAMEUI_OPTIONSDIALOG_H
#define GAMEUI_OPTIONSDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyDialog.h"

class COptionsDialog : public vgui2::PropertyDialog
{
public:
	COptionsDialog( vgui2::Panel * arg1 );
	virtual ~COptionsDialog(  );
	void Run(  );
	virtual void Activate(  );
protected:
	virtual void SetTitle( const char * arg1, bool arg2 );
	virtual void OnClose(  );
};

#endif // GAMEUI_OPTIONSDIALOG_H
