#ifndef VCONTROLSLISTPANEL_H
#define VCONTROLSLISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/SectionedListPanel.h"

class CInlineEditPanel;

class VControlsListPanel : public vgui2::SectionedListPanel
{
private:
	bool m_bCaptureMode;
	int m_nClickRow;
	vgui2::HFont m_hFont;
	CInlineEditPanel * m_pInlineEditPanel;
	int m_iMouseX;
	int m_iMouseY;
public:
	VControlsListPanel( vgui2::Panel * arg1, const char * arg2 );
	virtual ~VControlsListPanel(  );
	virtual void StartCaptureMode( vgui2::HCursor arg1 );
	virtual void EndCaptureMode( vgui2::HCursor arg1 );
	virtual bool IsCapturing(  );
	virtual void SetItemOfInterest( int arg1 );
	virtual int GetItemOfInterest(  );
	virtual void OnMousePressed( vgui2::MouseCode arg1 );
	virtual void OnMouseDoublePressed( vgui2::MouseCode arg1 );
private:
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
};

#endif // VCONTROLSLISTPANEL_H
