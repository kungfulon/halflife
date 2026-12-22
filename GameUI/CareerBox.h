#ifndef CAREERBOX_H
#define CAREERBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "vgui/Dar.h"
class CCvarTextEntry;
class CCvarToggleCheckButton;
class CCareerButton;
namespace vgui2 { class CBitmapImagePanel; }

class CCareerBaseBox : public vgui2::Frame
{
private:
	vgui2::Button * m_pOkButton;
	vgui2::Button * m_pCancelButton;
	vgui2::Dar<vgui2::Button*> m_buttons;
	vgui2::CBitmapImagePanel * m_pTopLeftPanel;
	vgui2::CBitmapImagePanel * m_pTopRightPanel;
	vgui2::CBitmapImagePanel * m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel * m_pBottomRightPanel;
	Color m_bgColor;
	vgui2::Label * m_pTextLabel;
	bool m_cancelFocus;
public:
	CCareerBaseBox( vgui2::Panel * arg1, const char * arg2, bool arg3 );
	virtual void ShowWindow(  );
	virtual void DoModal(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void PaintBackground(  );
	virtual void PerformLayout(  );
	void SetLabelText( const wchar_t * arg1 );
	void SetCancelButtonAsDefault(  );
protected:
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
	virtual void OnCommand( const char * arg1 );
	void AddButton( vgui2::Button * arg1 );
};

class CCareerQueryBox : public CCareerBaseBox
{
public:
	CCareerQueryBox( const char * arg1, const char * arg2, const char * arg3, vgui2::Panel * arg4 );
	CCareerQueryBox( const wchar_t * arg1, const wchar_t * arg2, const char * arg3, vgui2::Panel * arg4 );
	virtual ~CCareerQueryBox(  );
};

class CCareerDifficultyBox : public CCareerBaseBox
{
private:
	CCareerButton * m_pFocusButton;
	CCvarToggleCheckButton * m_pEnableTutorCheck;
public:
	CCareerDifficultyBox( const char * arg1, vgui2::Panel * arg2 );
	virtual ~CCareerDifficultyBox(  );
	virtual void ShowWindow(  );
	virtual void OnCommand( const char * arg1 );
};

class CCareerNewProfileBox : public CCareerBaseBox
{
private:
	CCvarTextEntry * m_pEntry;
public:
	CCareerNewProfileBox( const char * arg1, vgui2::Panel * arg2 );
	virtual void ShowWindow(  );
	virtual ~CCareerNewProfileBox(  );
protected:
	virtual void OnCommand( const char * arg1 );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
};

#endif // CAREERBOX_H
