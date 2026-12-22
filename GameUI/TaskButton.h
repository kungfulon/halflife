#ifndef GAMEUI_TASKBUTTON_H
#define GAMEUI_TASKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Label.h"
#include "vgui_controls/Image.h"
#include "vgui/IVGui.h"

class CWindowStateImage : public vgui2::Image
{
private:
	int m_iState;
public:
	CWindowStateImage(  );
	void SetTall( int arg1 );
	void SetFocused(  );
	void SetOutOfFocus(  );
	void SetMinimized(  );
private:
	virtual void Paint(  );
};

class CTaskButton : public vgui2::Label
{
private:
	vgui2::HPanel m_hTask;
	bool m_bHasTitle;
	bool m_bSelected;
	Color m_SelectedColor;
	Color m_LabelColor;
	CWindowStateImage m_WindowStateImage;
public:
	CTaskButton( vgui2::Panel * arg1, vgui2::VPANEL arg2 );
	virtual ~CTaskButton(  );
	void SetTitle( const wchar_t * arg1 );
	void SetSelected( bool arg1 );
	bool ShouldDisplay(  );
	vgui2::VPANEL GetTaskPanel(  );
protected:
	virtual void OnMousePressed( vgui2::MouseCode arg1 );
	virtual void OnMouseDoublePressed( vgui2::MouseCode arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
};

#endif // GAMEUI_TASKBUTTON_H
