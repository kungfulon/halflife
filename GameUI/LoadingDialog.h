#ifndef GAMEUI_LOADINGDIALOG_H
#define GAMEUI_LOADINGDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "steamloginfailure.h"
namespace vgui2 { class ProgressBar; class Label; class Button; }
class CareerRichText;
class CBitmapImagePanel;

class CLoadingDialog : public vgui2::Frame
{
private:
	vgui2::ProgressBar * m_pProgress;
	vgui2::ProgressBar * m_pProgress2;
	vgui2::Label * m_pInfoLabel;
	vgui2::Label * m_pTimeRemainingLabel;
	vgui2::Button * m_pCancelButton;
	CareerRichText * m_pCareerMapDescLabel;
	vgui2::Label * m_pCareerMapLabel;
	vgui2::Label * m_pCareerScenarioInfo;
	CBitmapImagePanel * m_pCareerMapImagePanel;
	float m_switchTime;
	int m_iRangeMin;
	int m_iRangeMax;
	bool m_bShowingSecondaryProgress;
	float m_flProgress;
	float m_flSecondaryProgress;
	float m_flLastSecondaryProgressUpdateTime;
	float m_flSecondaryProgressStartTime;
	bool m_isCareerLoadingDialog;
	bool m_isHttpDownloadDialog;
	bool m_bShowingVACInfo;
	bool m_bShowingVACError;
	char m_szUserName[64];
public:
	CLoadingDialog( vgui2::Panel * arg1 );
	virtual ~CLoadingDialog(  );
	void DisplayProgressBar( const char * arg1, const char * arg2 );
	void SetProgressPoint( int arg1 );
	void SetProgressRange( int arg1, int arg2 );
	void SetStatusText( const char * arg1 );
	void SetSecondaryProgress( float arg1 );
	void SetSecondaryProgressText( const char * arg1 );
	bool IsCareerLoadingDialog(  );
	void SwitchToPausedCareerDialog(  );
	void SwitchToHttpDownloadDialog( const char * arg1 );
	void DisplayGenericError( const char * arg1, const char * arg2 );
	void DisplayVACBannedError(  );
	void DisplayNoSteamConnectionError(  );
	void DisplaySteamConnectionError( const char * arg1, ESteamLoginFailure arg2 );
protected:
	virtual void OnCommand( const char * arg1 );
	virtual void PerformLayout(  );
	virtual void OnThink(  );
	virtual void OnClose(  );
	virtual void OnKeyCodePressed( vgui2::KeyCode arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	void SetupControlSettingsForErrorDisplay( const char * arg1 );
private:
	void CompleteSwitchToPausedCareerDialog(  );
};

#endif // GAMEUI_LOADINGDIALOG_H
