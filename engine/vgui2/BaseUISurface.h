#ifndef VGUI2_BASEUISURFACE_H
#define VGUI2_BASEUISURFACE_H

#include <string.h>
#include "EngineSurface.h"
#include "vgui/ISurface.h"
#include "utlsymbol.h"
#include "imousecontrol.h"

namespace vgui2
{
class IImage;
class Image;
}

class BaseUISurface : public vgui2::ISurface, public IMouseControl
{
	vgui2::IImage *m_pEmulatedMouseImage;
	IEngineSurface *_engineSurface;
	vgui2::VPANEL _embeddedPanel;
	vgui2::HCursor _currentCursor;
	vgui2::VPANEL _restrictedPanel;
	vgui2::HFont m_hCurrentFont;
	int m_iCurrentTexture;
	int m_iSurfaceBounds[4];
	CUtlVector<CUtlSymbol> m_CustomFontFileNames;
	IHTMLChromeController *m_pChromeController;
	bool _cursorLocked;
	static bool m_bTranslateExtendedKeys;
	int _proportionalBaseWidth;
	int _proportionalBaseHeight;
	bool _needMouse;
	bool _needKB;
	bool m_bVGUI2MouseControl;
	bool m_bAllowJavaScript;
	char m_szLanguage[32];
	bool m_bFullScreen;
	bool m_bSupportsEsc;
	int m_deltax;
	int m_deltay;
	bool m_bIgnoreMouseVisCalc;
	unsigned long m_MouseButtonDownTimeStamp;
	int m_MouseButtonDownX;
	int m_MouseButtonDownY;
	bool m_bGotMouseButtonDown;
	int _proportionalBaseWidth_HD;
	int _proportionalBaseHeight_HD;

public:
	BaseUISurface( void );
	virtual ~BaseUISurface( void );
	void Init(vgui2::VPANEL, IEngineSurface *, IHTMLChromeController *);
	virtual void Shutdown( void );
	void AppHandler(void *, void *);
	virtual bool IsMinimized(vgui2::VPANEL);
	virtual void RestrictPaintToSinglePanel(vgui2::VPANEL);
	virtual vgui2::VPANEL GetEmbeddedPanel( void );
	virtual void SetEmbeddedPanel(vgui2::VPANEL);
	virtual void RunFrame( void );
	virtual void GetScreenSize(int &, int &);
	virtual void SetAsTopMost( vgui2::VPANEL panel, bool state ) {}
	virtual void SetTitle(vgui2::VPANEL, const wchar_t *);
	virtual void SetAsToolBar( vgui2::VPANEL panel, bool state ) {}
	virtual vgui2::VPANEL GetNotifyPanel( void ) { return 0; }
	virtual void SetNotifyIcon( vgui2::VPANEL context, vgui2::HTexture icon, vgui2::VPANEL panelToReceiveMessages, const char *text ) {}
	virtual bool RecreateContext( vgui2::VPANEL panel ) { return true; }
	virtual void SetTopLevelFocus(vgui2::VPANEL);
	virtual int GetPopupCount( void );
	virtual vgui2::VPANEL GetPopup(int);
	virtual void SolveTraverse(vgui2::VPANEL, bool);
	virtual void PaintTraverse(vgui2::VPANEL);
	virtual void SetCursor(vgui2::HCursor);
	virtual bool IsCursorVisible( void );
	virtual void LockCursor( void );
	virtual void UnlockCursor( void );
	virtual void PushMakeCurrent(vgui2::VPANEL, bool);
	virtual void PopMakeCurrent(vgui2::VPANEL);
	virtual bool setFullscreenMode(int, int, int);
	virtual void setWindowedMode( void );
	virtual void SetAsTopMost(bool);
	virtual void SetAsToolBar(bool);
	virtual bool SupportsFeature(vgui2::ISurface::SurfaceFeature_e);
	virtual bool HasFocus( void );
	virtual bool IsWithin(int, int);
	virtual void CreatePopup(vgui2::VPANEL, bool, bool, bool, bool, bool);
	virtual void Invalidate(vgui2::VPANEL);
	virtual void DrawPrintText(const wchar_t *, int);
	virtual void DrawUnicodeChar(wchar_t);
	virtual void DrawUnicodeCharAdd(wchar_t);
	virtual void DrawSetTextFont(vgui2::HFont);
	virtual void AddPanel(vgui2::VPANEL);
	virtual void ReleasePanel(vgui2::VPANEL);
	virtual void MovePopupToFront(vgui2::VPANEL);
	virtual void MovePopupToBack(vgui2::VPANEL);
	virtual bool ShouldPaintChildPanel(vgui2::VPANEL);
	virtual void PanelRequestFocus(vgui2::VPANEL);
	virtual void SetPanelVisible(vgui2::VPANEL, bool);
	virtual void EnableMouseCapture(bool);
	virtual void ApplyChanges( void );
	virtual void DrawFilledRect(int, int, int, int);
	virtual void DrawOutlinedRect(int, int, int, int);
	virtual void DrawLine(int, int, int, int);
	virtual void DrawPolyLine(int *, int *, int);
	virtual void DrawTexturedPolygon(vgui2::VGuiVertex *, int);
	virtual void DrawSetTextureRGBA(int, const unsigned char *, int, int, int, bool);
	virtual void DrawSetTexture(int);
	virtual void DrawTexturedRect(int, int, int, int);
	virtual void DrawTexturedRectAdd(int, int, int, int);
	virtual int CreateNewTextureID(bool);
	virtual bool IsTextureIDValid(int);
	virtual void DrawSetColor(int, int, int, int);
	virtual void DrawSetColor(Color);
	virtual void DrawSetTextColor(int, int, int, int);
	virtual void DrawSetTextColor(Color);
	virtual void DrawSetTextPos(int, int);
	virtual void DrawGetTextPos(int &, int &);
	virtual void DrawPrintChar(int, int, int, int, float, float, float, float);
	virtual void DrawFlushText( void );
	virtual void CreateBrowser(vgui2::VPANEL, IHTMLResponses *, bool, const char *);
	virtual void RemoveBrowser(vgui2::VPANEL, IHTMLResponses *);
	virtual void DrawSetTextureFile(int, const char *, int, bool);
	virtual void DrawGetTextureSize(int, int &, int &);
	virtual void EnableMouseCapture(vgui2::VPANEL, bool);
	virtual void SwapBuffers(vgui2::VPANEL);
	virtual void PlaySound(const char *);
	virtual void SetNotifyIcon(vgui2::Image *, vgui2::VPANEL, const char *);
	virtual void SetMinimized(vgui2::VPANEL, bool);
	virtual void FlashWindow(vgui2::VPANEL, bool);
	virtual void BringToFront(vgui2::VPANEL);
	virtual void SetForegroundWindow(vgui2::VPANEL);
	virtual void SetModalPanel(vgui2::VPANEL);
	virtual vgui2::VPANEL GetModalPanel( void );
	virtual bool SetWatchForComputerUse(bool);
	virtual double GetTimeSinceLastUse( void );
	virtual void GetWorkspaceBounds(int &, int &, int &, int &);
	virtual vgui2::HFont CreateFont( void );
	virtual bool AddGlyphSetToFont(vgui2::HFont, const char *, int, int, int, int, int, int, int);
	virtual int GetFontTall(vgui2::HFont);
	virtual int GetFontBlur(vgui2::HFont);
	virtual bool IsAdditive(vgui2::HFont);
	virtual int GetFontAscent(vgui2::HFont, wchar_t);
	virtual void GetCharABCwide(vgui2::HFont, int, int &, int &, int &);
	virtual int GetCharacterWidth(vgui2::HFont, int);
	virtual void GetTextSize(vgui2::HFont, const wchar_t *, int &, int &);
	virtual bool AddCustomFontFile(const char *);
	void DrawSetSubTextureRGBA(int, int, int, const unsigned char *, int, int);
	void SetScreenBounds(int, int, int, int);
	virtual void GetAbsoluteWindowBounds(int &, int &, int &, int &);
	virtual vgui2::VPANEL GetTopmostPopup( void );
	virtual void SetTranslateExtendedKeys( bool state ) { m_bTranslateExtendedKeys = state; }
	virtual void GetProportionalBase(int &, int &);
	virtual void SetProportionalBase( int width, int height )
	{
		_proportionalBaseWidth = width;
		_proportionalBaseHeight = height;
	}
	virtual void CalculateMouseVisible( void );
	virtual bool NeedKBInput( void );
	virtual bool HasCursorPosFunctions( void ) { return true; }
	virtual void SurfaceGetCursorPos(int &, int &);
	virtual void SurfaceSetCursorPos(int, int);
	virtual bool VGUI2MouseControl( void ) { return m_bVGUI2MouseControl; }
	virtual void SetVGUI2MouseControl( bool state ) { m_bVGUI2MouseControl = state; }
	virtual void SetAllowHTMLJavaScript( bool state ) { m_bAllowJavaScript = state; }
	void ResetCurrentTexture( void ) { m_iCurrentTexture = 0; }
	void ResetViewPort( void ) { _engineSurface->resetViewPort(); }
	void DrawSetTextureRGBAWithAlphaChannel(int, const unsigned char *, int, int, int, bool);
	virtual void SetLanguage( const char *pchLang )
	{
		if ( pchLang )
			strncpy( m_szLanguage, pchLang, sizeof( m_szLanguage ) );
		else
			strcpy( m_szLanguage, "english" );
	}
	virtual const char *GetLanguage( void ) { return m_szLanguage; }
	bool BIsFullScreen( void );
	void GetMouseDelta(int *, int *);
	void IgnoreMouseVisibility( bool bState ) { m_bIgnoreMouseVisCalc = bState; }
	virtual IHTMLChromeController *AccessChromeHTMLController( void ) { return m_pChromeController; }
	virtual void SetSupportsEsc( bool bSupportsEsc ) { m_bSupportsEsc = bSupportsEsc; }
	virtual bool DeleteTextureByID(int);
	virtual void DrawUpdateRegionTextureBGRA(int, int, int, const unsigned char *, int, int);
	virtual void DrawSetTextureBGRA(int, const unsigned char *, int, int);
	virtual vgui2::IHTML *CreateHTMLWindow( vgui2::IHTMLEvents *events, vgui2::VPANEL context ) { return NULL; }
	virtual void PaintHTMLWindow( vgui2::IHTML *htmlwin ) {}
	virtual void DeleteHTMLWindow( vgui2::IHTML *htmlwin ) {}
	virtual void GetHDProportionalBase(int &, int &);
	virtual void SetHDProportionalBase( int nWidth, int nHeight )
	{
		_proportionalBaseWidth_HD = nWidth;
		_proportionalBaseHeight_HD = nHeight;
	}

private:
	enum { BASE_HEIGHT = 480, BASE_WIDTH = 640 };
	enum { BASE_HEIGHT_HD = 720, BASE_WIDTH_HD = 1280 };

	void InternalSolveTraverse(vgui2::VPANEL);
	void InternalThinkTraverse(vgui2::VPANEL);
	void InternalSchemeSettingsTraverse(vgui2::VPANEL, bool);
};

static_assert( sizeof( BaseUISurface ) == 164, "BaseUISurface ABI" );
extern BaseUISurface g_BaseUISurface;
extern bool s_bCursorVisible;

#endif // VGUI2_BASEUISURFACE_H
