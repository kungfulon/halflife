#include "vgui_controls/Frame.h"
#include "../../common/compiler.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/MenuButton.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/FocusNavGroup.h"
#include "vgui/IScheme.h"
#include "vgui/IBorder.h"
#include "vgui/ILocalize.h"
#include "vgui/Cursor.h"
#include "vgui/IImage.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <wctype.h>
#include <wchar.h>
#include "../../common/stricmp.h"
#include "utlsymbol.h"

using namespace vgui2;

const int SNAP_RANGE = 10;
const int CAPTION_TITLE_BORDER = 7;

extern CUtlSymbolTable g_ButtonSoundNames;

namespace
{
	class GripPanel : public Panel
	{
	protected:
		Frame * _frame;
		int _dragMultX;
		int _dragMultY;
		bool _dragging;
		int _dragOrgPos[2];
		int _dragOrgSize[2];
		int _dragStart[2];
		IImage * m_pImage;
	public:
		GripPanel( Frame *dragFrame, const char *name, int xdir, int ydir )
			: Panel( dragFrame, name )
		{
			_frame = dragFrame;
			_dragging = false;
			_dragMultX = xdir;
			_dragMultY = ydir;
			SetPaintEnabled( false );
			SetPaintBackgroundEnabled( false );
			SetPaintBorderEnabled( false );
			if ( xdir == 1 && ydir == 1 )
			{
				SetPaintEnabled( true );
				SetPaintBackgroundEnabled( true );
			}
			m_pImage = scheme()->GetImage( "resource/icon_resizer", false );
			int wide, tall;
			m_pImage->GetSize( wide, tall );
			m_pImage->SetSize( GetProportionalScaledValue( wide ), GetProportionalScaledValue( tall ) );
		}
		virtual void moved( int dx, int dy )
		{
			if ( !_frame->IsSizeable() ) return;
			int newX = _dragOrgPos[0], newY = _dragOrgPos[1];
			int newWide = _dragOrgSize[0], newTall = _dragOrgSize[1];
			int minWide, minTall;
			_frame->GetMinimumSize( minWide, minTall );
			newWide += _dragMultX * dx;
			if ( _dragMultX == -1 )
			{
				if ( newWide < minWide )
				{
					dx = _dragOrgSize[0] - minWide;
				}
				newX += dx;
			}
			newTall += _dragMultY * dy;
			if ( _dragMultY == -1 )
			{
				if ( newTall < minTall )
				{
					dy = _dragOrgSize[1] - minTall;
				}
				newY += dy;
			}
			_frame->SetPos( newX, newY );
			_frame->SetSize( newWide, newTall );
			_frame->InvalidateLayout( false, false );
			_frame->Repaint();
		}
		virtual void OnCursorMoved( int x, int y )
		{
			if ( _dragging )
			{
				if ( !input()->IsMouseDown( MOUSE_LEFT ) )
				{
					OnMouseReleased( MOUSE_LEFT );
				}
				else
				{
					input()->GetCursorPos( x, y );
					moved( x - _dragStart[0], y - _dragStart[1] );
					_frame->Repaint();
				}
			}
		}
		virtual void OnMousePressed( MouseCode code )
		{
			if ( code == MOUSE_LEFT )
			{
				_dragging = true;
				int x, y;
				input()->GetCursorPos( x, y );
				_dragStart[0] = x;
				_dragStart[1] = y;
				_frame->GetPos( _dragOrgPos[0], _dragOrgPos[1] );
				_frame->GetSize( _dragOrgSize[0], _dragOrgSize[1] );
				input()->SetMouseCapture( GetVPanel() );
				VPANEL focus = input()->GetFocus();
				if ( !focus || !ipanel()->HasParent( focus, _frame->GetVPanel() ) )
				{
					_frame->RequestFocus( 0 );
				}
				_frame->Repaint();
			}
		}
		virtual void Paint()
		{
			if ( m_pImage )
			{
				m_pImage->Paint();
			}
		}
		virtual void PaintBackground()
		{
			if ( m_pImage )
			{
				m_pImage->Paint();
			}
		}
		virtual void OnMouseReleased( MouseCode code )
		{
			_dragging = false;
			input()->SetMouseCapture( 0 );
		}
		virtual void OnMouseCaptureLost()
		{
			Panel::OnMouseCaptureLost();
			_dragging = false;
		}
		virtual void ApplySchemeSettings( IScheme *pScheme )
		{
			Panel::ApplySchemeSettings( pScheme );
			Panel::SetFgColor( Panel::GetSchemeColor( "BorderBright", pScheme ) );
			Panel::SetBgColor( Panel::GetSchemeColor( "BorderSelection", pScheme ) );
		}
	};
	class CaptionGripPanel : public GripPanel
	{
	public:
		CaptionGripPanel( Frame *frame, const char *name )
			: GripPanel( frame, name, 0, 0 )
		{
		}
		virtual void moved( int dx, int dy )
		{
			if ( !_frame->IsMoveable() )
			{
				return;
			}
			int newX = _dragOrgPos[0] + dx;
			int newY = _dragOrgPos[1] + dy;
			int wx, wy, ww, wt;
			surface()->GetWorkspaceBounds( wx, wy, ww, wt );
			getInsideSnapPosition( wx, wy, ww, wt, newX, newY );
			VPANEL root = surface()->GetEmbeddedPanel();
			for ( int i = 0; i < ipanel()->GetChildCount( root ); ++i )
			{
				VPANEL child = ipanel()->GetChild( root, i );
				tryToDock( child, newX, newY );
			}
			_frame->SetPos( newX, newY );
		}
		void tryToDock( VPANEL window, int &newX, int &newY )
		{
			if ( window == _frame->GetVPanel() )
			{
				return;
			}
			int cx, cy, cw, ct;
			if ( ipanel()->IsVisible( window ) && ipanel()->IsPopup( window ) )
			{
				ipanel()->GetAbsPos( window, cx, cy );
				ipanel()->GetSize( window, cw, ct );
				bool snapped = getOutsideSnapPosition( cx, cy, cw, ct, newX, newY );
				if ( snapped )
				{
					return;
				}
			}
			for ( int i = 0; i < ipanel()->GetChildCount( window ); ++i )
			{
				VPANEL child = ipanel()->GetChild( window, i );
				tryToDock( child, newX, newY );
			}
		}
		bool getInsideSnapPosition( int boundX, int boundY, int boundWide, int boundTall, int &snapToX, int &snapToY )
		{
			int wide, tall;
			_frame->GetSize( wide, tall );
			bool snapped = false;
			if ( abs( snapToX - boundX ) < SNAP_RANGE )
			{
				snapToX = boundX;
				snapped = true;
			}
			else if ( abs( snapToX + wide - ( boundX + boundWide ) ) < SNAP_RANGE )
			{
				snapToX = boundX + boundWide - wide;
				snapped = true;
			}
			if ( abs( snapToY - boundY ) < SNAP_RANGE )
			{
				snapToY = boundY;
				snapped = true;
			}
			else if ( abs( snapToY + tall - ( boundY + boundTall ) ) < SNAP_RANGE )
			{
				snapToY = boundY + boundTall - tall;
				snapped = true;
			}
			return snapped;
		}
		bool getOutsideSnapPosition( int left, int top, int boundWide, int boundTall, int &snapToX, int &snapToY )
		{
			bool snapped = false;
			int right = left + boundWide;
			int bottom = top + boundTall;
			int wide, tall;
			_frame->GetSize( wide, tall );
			bool horizSnappable = ( snapToY > top && snapToY < bottom ) ||
				( snapToY + tall > top && snapToY + tall < bottom ) ||
				( snapToY < top && snapToY + tall > bottom );
			bool vertSnappable = ( snapToX > left && snapToX < right ) ||
				( snapToX + wide > left && snapToX + wide < right ) ||
				( snapToX < left && snapToX + wide > right );
			if ( !horizSnappable && !vertSnappable )
			{
				return false;
			}
			if ( snapToX <= right + SNAP_RANGE && snapToX >= right - SNAP_RANGE )
			{
				if ( horizSnappable )
				{
					snapToX = right;
					snapped = true;
				}
			}
			else if ( snapToX + wide >= left - SNAP_RANGE && snapToX + wide <= left + SNAP_RANGE && horizSnappable )
			{
				snapToX = left - wide;
				snapped = true;
			}
			if ( snapToY <= bottom + SNAP_RANGE && snapToY >= bottom - SNAP_RANGE )
			{
				if ( vertSnappable )
				{
					snapToY = bottom;
					snapped = true;
				}
			}
			else if ( snapToY + tall <= top + SNAP_RANGE && snapToY + tall >= top - SNAP_RANGE && vertSnappable )
			{
				snapToY = top - tall;
				snapped = true;
			}
			return snapped;
		}
	};
}

namespace vgui2
{
	class FrameButton : public Button
	{
	public:
		enum 
		{
			BUTTON_SIDE = 18,
		};
	private:
		IBorder *_brightBorder, *_depressedBorder, *_disabledBorder;
		Color _enabledFgColor, _enabledBgColor;
		Color _disabledFgColor, _disabledBgColor;
		bool _disabledLook;
		IImage * m_pImage;
	public:
		FrameButton( Panel *parent, const char *name, const char *text )
			: Button( parent, name, "" )
		{
			SetSize( BUTTON_SIDE, BUTTON_SIDE );
			_brightBorder = NULL;
			_depressedBorder = NULL;
			_disabledBorder = NULL;
			_disabledLook = true;
			SetContentAlignment( a_northwest );
			SetTextInset( 2, 1 );
			m_pImage = scheme()->GetImage( text, true );
		}
		virtual void ApplySchemeSettings( IScheme *pScheme )
		{
			Button::ApplySchemeSettings( pScheme );
			_enabledBgColor = GetSchemeColor( "TitleButtonBgColor", pScheme );
			_enabledFgColor = GetSchemeColor( "TitleButtonFgColor", pScheme );
			_disabledBgColor = GetSchemeColor( "TitleButtonDisabledBgColor", pScheme );
			_disabledFgColor = GetSchemeColor( "TitleButtonDisabledFgColor", pScheme );
			_brightBorder = pScheme->GetBorder( "TitleButtonBorder" );
			_depressedBorder = pScheme->GetBorder( "TitleButtonDepressedBorder" );
			_disabledBorder = pScheme->GetBorder( "TitleButtonDisabledBorder" );
			SetDisabledLook( _disabledLook );
			if ( m_pImage )
			{
				AddImage( m_pImage, 0 );
			}
		}
		virtual IBorder *GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
		{
			if ( _disabledLook )
			{
				return _disabledBorder;
			}
			return depressed ? _depressedBorder : _brightBorder;
		}
		virtual void SetDisabledLook( bool state )
		{
			_disabledLook = state;
			if ( !state )
			{
				SetDefaultColor( _enabledFgColor, _enabledBgColor );
				SetArmedColor( _enabledFgColor, _enabledBgColor );
				SetDepressedColor( _enabledFgColor, _enabledBgColor );
			}
			else
			{
				SetDefaultColor( _disabledFgColor, _disabledBgColor );
				SetArmedColor( _disabledFgColor, _disabledBgColor );
				SetDepressedColor( _disabledFgColor, _disabledBgColor );
			}
		}
		virtual void PerformLayout()
		{
			Button::PerformLayout();
			Repaint();
		}
		virtual void OnMousePressed( MouseCode code )
		{
			if ( IsEnabled() && IsMouseClickEnabled( code ) && IsUseCaptureMouseEnabled() )
			{
				SetSelected( true );
				Repaint();
				input()->SetMouseCapture( GetVPanel() );
			}
		}
	};
	class FrameSystemButton : public MenuButton
	{
	public:
		class FrameSystemButton_RegisterMap
		{
		public:
			FrameSystemButton_RegisterMap() { FrameSystemButton::ChainToMap(); }
		};
		FrameSystemButton_RegisterMap m_RegisterClass;
	private:
		IImage *_enabled, *_disabled;
		Color _enCol, _disCol;
		bool _respond;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "FrameSystemButton" );
			MessageMapItem_t entry;
			entry.name = scriptname;
			entry.func = function;
			entry.numParams = paramCount;
			entry.firstParamType = (DataType_t)p1type;
			entry.firstParamName = p1name;
			entry.secondParamType = (DataType_t)p2type;
			entry.secondParamName = p2name;
			entry.nameSymbol = 0;
			entry.firstParamSymbol = 0;
			entry.secondParamSymbol = 0;
			map->entries.AddToTail( entry );
		}
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "FrameSystemButton" );
				map->pfnClassName = GetPanelClassName;
				if ( HLSDK_LIKELY( map != NULL ) )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "FrameSystemButton" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "FrameSystemButton"; }
		static const char *GetPanelBaseClassName() { return "MenuButton"; }
		FrameSystemButton( Panel *parent, const char *panelName )
			: MenuButton( parent, panelName, "" )
		{
			_enabled = NULL;
			_disabled = NULL;
			_respond = true;
			SetEnabled( false );
			SetMouseClickEnabled( MOUSE_RIGHT, true );
		}
		virtual void ApplySchemeSettings( IScheme *pScheme )
		{
			Button::ApplySchemeSettings( pScheme );
			_enCol = GetSchemeColor( "TitleBarBgColor", pScheme );
			_disCol = GetSchemeColor( "TitleBarDisabledBgColor", pScheme );
			_enabled = scheme()->GetImage( pScheme->GetResourceString( "TitleBarIcon" ), true );
			_disabled = scheme()->GetImage( pScheme->GetResourceString( "TitleBarDisabledIcon" ), true );
			SetTextInset( 0, 0 );
			SetEnabled( IsEnabled() );
		}
		virtual IBorder *GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
		{
			return NULL;
		}
		virtual void SetEnabled( bool state )
		{
			Label::SetEnabled( state );
			if ( IsEnabled() )
			{
				if ( _enabled )
				{
					SetImageAtIndex( 0, _enabled, 0 );
				}
				SetBgColor( _enCol );
				SetDefaultColor( _enCol, _enCol );
				SetArmedColor( _enCol, _enCol );
				SetDepressedColor( _enCol, _enCol );
			}
			else
			{
				if ( _disabled )
				{
					SetImageAtIndex( 0, _disabled, 0 );
				}
				SetBgColor( _disCol );
				SetDefaultColor( _disCol, _disCol );
				SetArmedColor( _disCol, _disCol );
				SetDepressedColor( _disCol, _disCol );
			}
		}
		void SetResponsive( bool state ) { _respond = state; }
		virtual void OnMousePressed( MouseCode code )
		{
			if ( _respond )
			{
				Button::OnMousePressed( code );
			}
		}
		virtual void OnMouseDoublePressed( MouseCode code )
		{
			if ( _respond && code == MOUSE_LEFT )
			{
				PostMessage( GetVParent(), new KeyValues( "CloseFrameButtonPressed" ), 0.0f );
			}
		}
	};
}

Frame::Frame( Panel *parent, const char *panelName, bool showTaskbarIcon, bool bForceProportional )
	: EditablePanel( parent, panelName )
{
	if ( bForceProportional )
	{
		SetProportional( true );
	}
	SetVisible( false );
	MakePopup( showTaskbarIcon, false );
	_title = NULL;
	m_hPreviousModal = 0;
	_moveable = true;
	_sizeable = true;
	_hasFocus = false;
	_flashWindow = false;
	_drawTitleBar = true;
	m_bDeleteSelfOnClose = false;
	SetTitle( "Untitled", parent == NULL );
	SetBuildGroup( GetBuildGroup() );
	SetMinimumSize( GetProportionalScaledValue( 128 ), GetProportionalScaledValue( 66 ) );
	_sysMenu = NULL;
	GetFocusNavGroup().SetFocusTopLevel( true );
	m_sCloseSoundName = UTL_INVAL_SYMBOL;
	m_sOpenSoundName = UTL_INVAL_SYMBOL;
	_topGrip = new GripPanel( this, NULL, 0, -1 );
	_bottomGrip = new GripPanel( this, NULL, 0, 1 );
	_leftGrip = new GripPanel( this, NULL, -1, 0 );
	_rightGrip = new GripPanel( this, NULL, 1, 0 );
	_topLeftGrip = new GripPanel( this, NULL, -1, -1 );
	_topRightGrip = new GripPanel( this, NULL, 1, -1 );
	_bottomLeftGrip = new GripPanel( this, NULL, -1, 1 );
	_bottomRightGrip = new GripPanel( this, NULL, 1, 1 );
	_captionGrip = new CaptionGripPanel( this, NULL );
	_captionGrip->SetCursor( dc_arrow );
	_minimizeButton = new FrameButton( this, NULL, "resource/icon_minimize" );
	_minimizeButton->AddActionSignalTarget( this );
	_minimizeButton->SetCommand( new KeyValues( "Minimize" ) );
	_maximizeButton = new FrameButton( this, NULL, "resource/icon_maximize" );
	SetMaximizeButtonVisible( false );
	_minimizeToSysTrayButton = new FrameButton( this, NULL, "" );
	_minimizeToSysTrayButton->SetCommand( "MinimizeToSysTray" );
	SetMinimizeToSysTrayButtonVisible( false );
	_closeButton = new FrameButton( this, NULL, "resource/icon_close" );
	_closeButton->AddActionSignalTarget( this );
	_closeButton->SetCommand( new KeyValues( "CloseFrameButtonPressed" ) );
	surface()->SetSupportsEsc( true );
	if ( !surface()->SupportsFeature( ISurface::FRAME_MINIMIZE_MAXIMIZE ) )
	{
		SetMinimizeButtonVisible( false );
		SetMaximizeButtonVisible( false );
	}
	if ( parent )
	{
		SetMinimizeButtonVisible( false );
		SetMaximizeButtonVisible( false );
	}
	_menuButton = new FrameSystemButton( this, NULL );
	_menuButton->SetMenu( GetSysMenu() );
	SetupResizeCursors();
	int wide, tall;
	GetSize( wide, tall );
}

Frame::~Frame()
{
	delete _topGrip;
	delete _bottomGrip;
	delete _leftGrip;
	delete _rightGrip;
	delete _topLeftGrip;
	delete _topRightGrip;
	delete _bottomLeftGrip;
	delete _bottomRightGrip;
	delete _captionGrip;
	delete _minimizeButton;
	delete _maximizeButton;
	delete _closeButton;
	delete _menuButton;
	delete _title;
}

void Frame::SetupResizeCursors()
{
	if ( IsSizeable() )
	{
		_topGrip->SetCursor( dc_sizens );
		_bottomGrip->SetCursor( dc_sizens );
		_leftGrip->SetCursor( dc_sizewe );
		_rightGrip->SetCursor( dc_sizewe );
		_topLeftGrip->SetCursor( dc_sizenwse );
		_topRightGrip->SetCursor( dc_sizenesw );
		_bottomLeftGrip->SetCursor( dc_sizenesw );
		_bottomRightGrip->SetCursor( dc_sizenwse );
		_bottomRightGrip->SetPaintEnabled( true );
		_bottomRightGrip->SetPaintBackgroundEnabled( true );
	}
	else
	{
		_topGrip->SetCursor( dc_arrow );
		_bottomGrip->SetCursor( dc_arrow );
		_leftGrip->SetCursor( dc_arrow );
		_rightGrip->SetCursor( dc_arrow );
		_topLeftGrip->SetCursor( dc_arrow );
		_topRightGrip->SetCursor( dc_arrow );
		_bottomLeftGrip->SetCursor( dc_arrow );
		_bottomRightGrip->SetCursor( dc_arrow );
		_bottomRightGrip->SetPaintEnabled( false );
		_bottomRightGrip->SetPaintBackgroundEnabled( false );
	}
}

void Frame::Activate()
{
	if ( m_sOpenSoundName != UTL_INVAL_SYMBOL )
	{
		surface()->PlaySound( g_ButtonSoundNames.String( m_sOpenSoundName ) );
	}
	MoveToFront();
	RequestFocus( 0 );
	SetVisible( true );
	SetEnabled( true );
	surface()->SetMinimized( GetVPanel(), false );
}

void Frame::SetOpenSound( const char *pszSound )
{
	if ( pszSound ) m_sOpenSoundName = (UtlSymId_t)g_ButtonSoundNames.AddString( pszSound );
	else m_sOpenSoundName = -1;
}

void Frame::SetCloseSound( const char *pszSound )
{
	if ( pszSound ) m_sCloseSoundName = (UtlSymId_t)g_ButtonSoundNames.AddString( pszSound );
	else m_sCloseSoundName = -1;
}

void Frame::ActivateMinimized()
{
	Activate();
}

bool Frame::IsMinimized()
{
	return surface()->IsMinimized( GetVPanel() );
}

void Frame::MoveToCenterOfScreen()
{
	int wx, wy, ww, wt;
	surface()->GetWorkspaceBounds( wx, wy, ww, wt );
	SetPos( ( ww - GetWide() ) / 2, ( wt - GetTall() ) / 2 );
}

void Frame::LayoutProportional( FrameButton *bt )
{
	float scale = 1.0f;
	if ( IsProportional() )
	{
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );
		int proW, proH;
		GetProportionalBase( proW, proH );
		scale = (float)screenH / proH;
	}
	bt->SetSize( (int)( FrameButton::BUTTON_SIDE * scale ), (int)( FrameButton::BUTTON_SIDE * scale ) );
	bt->SetTextInset( (int)ceilf( 2 * scale ), (int)ceilf( scale ) );
}

void Frame::PerformLayout()
{
	EditablePanel::PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	const int DRAGGER_SIZE = GetProportionalScaledValue( 5 );
	const int CORNER_SIZE = GetProportionalScaledValue( 8 );
	const int CORNER_SIZE2 = CORNER_SIZE * 2;
	const int BOTTOMRIGHTSIZE = GetProportionalScaledValue( 18 );
	_topGrip->SetBounds( CORNER_SIZE, 0, wide - CORNER_SIZE2, DRAGGER_SIZE );
	_leftGrip->SetBounds( 0, CORNER_SIZE, DRAGGER_SIZE, tall - CORNER_SIZE2 );
	_topLeftGrip->SetBounds( 0, 0, CORNER_SIZE, CORNER_SIZE );
	_topRightGrip->SetBounds( wide - CORNER_SIZE, 0, CORNER_SIZE, CORNER_SIZE );
	_bottomLeftGrip->SetBounds( 0, tall - CORNER_SIZE, CORNER_SIZE, CORNER_SIZE );
	_bottomGrip->SetBounds( CORNER_SIZE, tall - DRAGGER_SIZE, wide - ( CORNER_SIZE + BOTTOMRIGHTSIZE ), DRAGGER_SIZE );
	_rightGrip->SetBounds( wide - DRAGGER_SIZE, CORNER_SIZE, DRAGGER_SIZE, tall - ( CORNER_SIZE + BOTTOMRIGHTSIZE ) );
	_bottomRightGrip->SetBounds( wide - BOTTOMRIGHTSIZE, tall - BOTTOMRIGHTSIZE, BOTTOMRIGHTSIZE, BOTTOMRIGHTSIZE );
	_captionGrip->SetSize( wide - GetProportionalScaledValue( 10 ), GetProportionalScaledValue( 23 ) );
	_topGrip->MoveToFront();
	_bottomGrip->MoveToFront();
	_leftGrip->MoveToFront();
	_rightGrip->MoveToFront();
	_topLeftGrip->MoveToFront();
	_topRightGrip->MoveToFront();
	_bottomLeftGrip->MoveToFront();
	_bottomRightGrip->MoveToFront();
	_maximizeButton->MoveToFront();
	_menuButton->MoveToFront();
	_minimizeButton->MoveToFront();
	_minimizeToSysTrayButton->MoveToFront();
	_menuButton->SetBounds( GetProportionalScaledValue( CAPTION_TITLE_BORDER ), GetProportionalScaledValue( 8 ),
		GetProportionalScaledValue( 18 ), GetProportionalScaledValue( 18 ) );
	float scale = 1.0f;
	if ( IsProportional() )
	{
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );
		int proW, proH;
		GetProportionalBase( proW, proH );
		scale = (float)screenH / proH;
	}
	int offset_start = (int)( 20 * scale );
	int offset = offset_start;
	int top_border_offset = (int)( 8 * scale );
	int side_border_offset = (int)( 5 * scale );
	if ( _closeButton->IsVisible() )
	{
		_closeButton->SetPos( wide - side_border_offset - offset, top_border_offset );
		offset += offset_start;
		LayoutProportional( _closeButton );
	}
	if ( _minimizeToSysTrayButton->IsVisible() )
	{
		_minimizeToSysTrayButton->SetPos( wide - side_border_offset - offset, top_border_offset );
		offset += offset_start;
		LayoutProportional( _minimizeToSysTrayButton );
	}
	if ( _maximizeButton->IsVisible() )
	{
		_maximizeButton->SetPos( wide - side_border_offset - offset, top_border_offset );
		offset += offset_start;
		LayoutProportional( _maximizeButton );
	}
	if ( _minimizeButton->IsVisible() )
	{
		_minimizeButton->SetPos( wide - side_border_offset - offset, top_border_offset );
		LayoutProportional( _minimizeButton );
	}
}

void Frame::SetTitle( const char *title, bool surfaceTitle )
{
	if ( !_title )
	{
		_title = new TextImage( "" );
	}
	_title->SetText( title );
	const char *newTitle = title;
	wchar_t unicodeText[128];
	unicodeText[0] = 0;
	if ( newTitle[0] == '#' )
	{
		StringIndex_t unlocalizedTextSymbol = localize()->FindIndex( newTitle + 1 );
		if ( unlocalizedTextSymbol != (StringIndex_t)-1 )
		{
			wcsncpy( unicodeText, localize()->GetValueByIndex( unlocalizedTextSymbol ), 128 );
		}
	}
	else
	{
		localize()->ConvertANSIToUnicode( newTitle, unicodeText, sizeof( unicodeText ) );
	}
	if ( surfaceTitle )
	{
		surface()->SetTitle( GetVPanel(), unicodeText );
	}
	Repaint();
}

void Frame::SetTitle( const wchar_t *title, bool surfaceTitle )
{
	if ( !_title )
	{
		_title = new TextImage( "" );
	}
	_title->SetText( title );
	if ( surfaceTitle )
	{
		surface()->SetTitle( GetVPanel(), title );
	}
	Repaint();
}

void Frame::InternalSetTitle( const char *title )
{
	SetTitle( title, true );
}

void Frame::SetMoveable( bool state )
{
	_moveable = state;
}

void Frame::SetSizeable( bool state )
{
	_sizeable = state;
	SetupResizeCursors();
}

bool Frame::IsMoveable()
{
	return _moveable;
}

bool Frame::IsSizeable()
{
	return _sizeable;
}

void Frame::GetClientArea( int &x, int &y, int &wide, int &tall )
{
	x = GetProportionalScaledValue( 5 );
	GetSize( wide, tall );
	if ( _drawTitleBar )
	{
		int captionTall = surface()->GetFontTall( _title->GetFont() );
		y = captionTall + GetProportionalScaledValue( 5 ) + GetProportionalScaledValue( 8 );
		tall = tall - GetProportionalScaledValue( 5 ) - y;
	}
	wide = wide - GetProportionalScaledValue( 5 ) - x;
}

void Frame::ApplyUserConfigSettings( KeyValues *userConfig )
{
	int wx, wy, ww, wt;
	surface()->GetWorkspaceBounds( wx, wy, ww, wt );
	int x, y, wide, tall;
	GetBounds( x, y, wide, tall );
	bool bNoSettings = false;
	if ( _moveable )
	{
		bNoSettings = !userConfig->FindKey( "xpos", false );
		x = userConfig->GetInt( "xpos", x );
		y = userConfig->GetInt( "ypos", y );
	}
	if ( _sizeable )
	{
		wide = userConfig->GetInt( "wide", wide );
		tall = userConfig->GetInt( "tall", tall );
	}
	if ( bNoSettings && GetDefaultScreenPosition( x, y, wide, tall ) )
	{
		bNoSettings = false;
	}
	int minWide, minTall;
	GetMinimumSize( minWide, minTall );
	if ( wide < minWide ) wide = minWide;
	if ( tall < minTall ) tall = minTall;
	if ( x + wide > ww ) x = wx + ww - wide;
	if ( y + tall > wt ) y = wy + wt - tall;
	if ( x < wx ) x = wx;
	if ( y < wy ) y = wy;
	SetBounds( x, y, wide, tall );
	if ( bNoSettings )
	{
		MoveToCenterOfScreen();
	}
	EditablePanel::ApplyUserConfigSettings( userConfig );
}

void Frame::GetUserConfigSettings( KeyValues *userConfig )
{
	if ( _moveable )
	{
		int x, y;
		GetPos( x, y );
		userConfig->SetInt( "xpos", x );
		userConfig->SetInt( "ypos", y );
	}
	if ( _sizeable )
	{
		int w, t;
		GetSize( w, t );
		userConfig->SetInt( "wide", w );
		userConfig->SetInt( "tall", t );
	}
	EditablePanel::GetUserConfigSettings( userConfig );
}

bool Frame::HasUserConfigSettings()
{
	return true;
}

bool Frame::GetDefaultScreenPosition( int &x, int &y, int &wide, int &tall )
{
	return false;
}

void Frame::PaintBackground()
{
	int wide = GetWide();
	int tall = surface()->GetFontTall( _title->GetFont() );
	Color titleColor = _titleBarDisabledBgColor;
	bool titleEnabled = false;
	EditablePanel::PaintBackground();
	VPANEL focus = input()->GetFocus();
	if ( focus && ipanel()->HasParent( focus, GetVPanel() ) )
	{
		titleEnabled = true;
		titleColor = _titleBarBgColor;
	}
	if ( _hasFocus != titleEnabled )
	{
		_hasFocus = titleEnabled;
		_minimizeButton->SetDisabledLook( !titleEnabled );
		_maximizeButton->SetDisabledLook( !titleEnabled );
		_closeButton->SetDisabledLook( !titleEnabled );
		_minimizeToSysTrayButton->SetDisabledLook( !titleEnabled );
		_menuButton->SetEnabled( titleEnabled );
		_minimizeButton->InvalidateLayout( false, false );
		_maximizeButton->InvalidateLayout( false, false );
		_minimizeToSysTrayButton->InvalidateLayout( false, false );
		_closeButton->InvalidateLayout( false, false );
		_menuButton->InvalidateLayout( false, false );
	}
	if ( _hasFocus && _flashWindow )
	{
		FlashWindowStop();
	}
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	IBorder *border = pScheme->GetBorder( "FrameBorder" );
	if ( border )
	{
		border->Paint( GetVPanel() );
	}
	if ( _drawTitleBar )
	{
		float scale = 1.0f;
		if ( IsProportional() )
		{
			int screenW, screenH;
			surface()->GetScreenSize( screenW, screenH );
			int proW, proH;
			GetProportionalBase( proW, proH );
			scale = (float)screenH / proH;
		}
		surface()->DrawSetColor( titleColor );
		surface()->DrawFilledRect( (int)( 5 * scale ), (int)( 5 * scale ), (int)( wide - 5 * scale ), (int)( 28 * scale ) );
		if ( _title )
		{
			if ( titleEnabled )
				_title->SetColor( _titleBarFgColor );
			else
				_title->SetColor( _titleBarDisabledFgColor );
			_title->SetPos( (int)( 28 * scale ), (int)( 9 * scale ) );
			_title->SetSize( (int)( wide - 72 * scale ), tall );
			_title->Paint();
		}
	}
}

void Frame::ApplySchemeSettings( IScheme *pScheme )
{
	EditablePanel::ApplySchemeSettings( pScheme );
	_titleBarFgColor = GetSchemeColor( "TitleBarFgColor", pScheme );
	_titleBarBgColor = GetSchemeColor( "TitleBarBgColor", pScheme );
	_titleBarDisabledFgColor = GetSchemeColor( "TitleBarDisabledFgColor", pScheme );
	_titleBarDisabledBgColor = GetSchemeColor( "TitleBarDisabledBgColor", pScheme );
	_title->SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	_title->ResizeImageToContent();
}

void Frame::ApplySettings( KeyValues *inResourceData )
{
	inResourceData->SetInt( "visible", -1 );
	EditablePanel::ApplySettings( inResourceData );
	if ( !inResourceData->GetInt( "settitlebarvisible", 1 ) )
	{
		SetTitleBarVisible( false );
	}
	const char *title = inResourceData->GetString( "title", "" );
	if ( title && *title )
	{
		SetTitle( title, true );
	}
}

void Frame::GetSettings( KeyValues *outResourceData )
{
	EditablePanel::GetSettings( outResourceData );
	outResourceData->SetInt( "settitlebarvisible", _drawTitleBar );
	if ( _title )
	{
		char buf[256];
		_title->GetUnlocalizedText( buf, 255 );
		if ( buf[0] )
		{
			outResourceData->SetString( "title", buf );
		}
	}
}

const char *Frame::GetDescription()
{
	static char buf[512];
	snprintf( buf, sizeof( buf ), "%s, string title", EditablePanel::GetDescription() );
	return buf;
}

void Frame::OnClose()
{
	if ( input()->GetAppModalSurface() == GetVPanel() )
	{
		input()->ReleaseAppModalSurface();
		if ( m_hPreviousModal )
		{
			input()->SetAppModalSurface( m_hPreviousModal );
			m_hPreviousModal = 0;
		}
	}
	SetVisible( false );
	EditablePanel::OnClose();
	if ( m_bDeleteSelfOnClose )
	{
		MarkForDeletion();
	}
}

void Frame::OnCloseFrameButtonPressed()
{
	if ( m_sCloseSoundName != UTL_INVAL_SYMBOL )
	{
		surface()->PlaySound( g_ButtonSoundNames.String( m_sCloseSoundName ) );
	}
	OnCommand( "Close" );
}

void Frame::OnCommand( const char *command )
{
	if ( !stricmp( command, "Close" ) )
	{
		Close();
	}
	else if ( !stricmp( command, "CloseModal" ) )
	{
		CloseModal();
	}
	else if ( !stricmp( command, "Minimize" ) )
	{
		OnMinimize();
	}
	else if ( !stricmp( command, "MinimizeToSysTray" ) )
	{
		OnMinimizeToSysTray();
	}
	else
	{
		EditablePanel::OnCommand( command );
	}
}

Menu *Frame::GetSysMenu()
{
	if ( !_sysMenu )
	{
		_sysMenu = new Menu( this, NULL );
		_sysMenu->SetVisible( false );
		_sysMenu->AddActionSignalTarget( this );
		_sysMenu->AddMenuItem( "Minimize", "#SysMenu_Minimize", "Minimize", this, NULL );
		_sysMenu->AddMenuItem( "Maximize", "#SysMenu_Maximize", "Maximize", this, NULL );
		_sysMenu->AddMenuItem( "Close", "#SysMenu_Close", "Close", this, NULL );
		Panel *menuItem = _sysMenu->FindChildByName( "Minimize", false );
		if ( menuItem ) menuItem->SetEnabled( _minimizeButton->IsVisible() );
		menuItem = _sysMenu->FindChildByName( "Maximize", false );
		if ( menuItem ) menuItem->SetEnabled( _maximizeButton->IsVisible() );
		menuItem = _sysMenu->FindChildByName( "Close", false );
		if ( menuItem ) menuItem->SetEnabled( _closeButton->IsVisible() );
	}
	return _sysMenu;
}

void Frame::SetSysMenu( Menu *menu )
{
	if ( _sysMenu != menu )
	{
		_sysMenu->MarkForDeletion();
		_sysMenu = menu;
		_menuButton->SetMenu( menu );
	}
}

void Frame::Close()
{
	OnClose();
}

void Frame::OnMinimize()
{
	surface()->SetMinimized( GetVPanel(), true );
}

void Frame::OnMinimizeToSysTray()
{
}

void Frame::OnMousePressed( MouseCode code )
{
	if ( !IsBuildGroupEnabled() )
	{
		VPANEL focus = input()->GetFocus();
		if ( !focus || !ipanel()->HasParent( focus, GetVPanel() ) )
		{
			RequestFocus( 0 );
		}
	}
	EditablePanel::OnMousePressed( code );
}

void Frame::SetMenuButtonVisible( bool state )
{
	_menuButton->SetVisible( state );
}

void Frame::SetMenuButtonResponsive( bool state )
{
	_menuButton->SetResponsive( state );
}

void Frame::SetMinimizeButtonVisible( bool state )
{
	_minimizeButton->SetVisible( state );
}

void Frame::SetMaximizeButtonVisible( bool state )
{
	_maximizeButton->SetVisible( state );
}

void Frame::SetMinimizeToSysTrayButtonVisible( bool state )
{
	_minimizeToSysTrayButton->SetVisible( state );
}

void Frame::SetCloseButtonVisible( bool state )
{
	_closeButton->SetVisible( state );
}

void Frame::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_ESCAPE && surface()->SupportsFeature( ISurface::ESCAPE_KEY ) )
	{
		PostMessage( this, new KeyValues( "CloseFrameButtonPressed" ), 0.0f );
		PostMessage( this, new KeyValues( "Command", "command", "Cancel" ), 0.0f );
	}
}

void Frame::OnKeyCodeReleased( KeyCode code )
{
}

void Frame::OnKeyFocusTicked()
{
}

void Frame::InternalFlashWindow()
{
	if ( _flashWindow )
	{
		_nextFlashState = true;
		surface()->FlashWindow( GetVPanel(), _nextFlashState );
		_nextFlashState = !_nextFlashState;
		PostMessage( this, new KeyValues( "FlashWindow" ), 1.8f );
	}
}

void Frame::OnChildAdded( VPANEL child )
{
	EditablePanel::OnChildAdded( child );
}

void Frame::FlashWindow()
{
	_flashWindow = true;
	_nextFlashState = true;
	InternalFlashWindow();
}

void Frame::FlashWindowStop()
{
	surface()->FlashWindow( GetVPanel(), false );
	_flashWindow = false;
}

void Frame::LoadControlSettings( const char *dialogResourceName, const char *pathID )
{
	EditablePanel::LoadControlSettings( dialogResourceName, pathID );
	Panel *defaultFocus = GetFocusNavGroup().GetDefaultPanel();
	if ( defaultFocus )
	{
		defaultFocus->RequestFocus( 0 );
	}
}

void Frame::OnKeyCodeTyped( KeyCode code )
{
	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
	bool alt = input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT );
	if ( shift && ctrl && alt && code == KEY_B )
	{
		ActivateBuildMode();
	}
	else if ( shift && ctrl && alt && code == KEY_R )
	{
		VPANEL top = surface()->GetEmbeddedPanel();
		if ( top )
		{
			Panel *panel = ipanel()->GetPanel( top, GetModuleName() );
			if ( panel )
			{
				scheme()->ReloadSchemes();
				panel->InvalidateLayout( false, true );
			}
		}
	}
	else if ( code == KEY_F4 && ctrl )
	{
		PostMessage( this, new KeyValues( "CloseFrameButtonPressed" ), 0.0f );
	}
	else if ( code == KEY_ENTER )
	{
		VPANEL panel = GetFocusNavGroup().GetCurrentDefaultButton();
		if ( panel && ipanel()->IsVisible( panel ) && ipanel()->IsEnabled( panel ) )
		{
			PostMessage( panel, new KeyValues( "Hotkey" ), 0.0f );
		}
	}
	else if ( code == KEY_TAB )
	{
	}
	else if ( code == KEY_ESCAPE && surface()->SupportsFeature( ISurface::ESCAPE_KEY ) && input()->GetAppModalSurface() == GetVPanel() )
	{
		CloseModal();
	}
}

void Frame::OnKeyTyped( wchar_t unichar )
{
	Panel *panel = GetFocusNavGroup().FindPanelByHotkey( towlower( unichar ) );
	if ( panel )
	{
		PostMessage( panel, new KeyValues( "Hotkey" ), 0.0f );
	}
}

void Frame::SetTitleBarVisible( bool state )
{
	_drawTitleBar = state;
	SetMenuButtonVisible( state );
	SetMinimizeButtonVisible( state );
	SetMaximizeButtonVisible( state );
	SetCloseButtonVisible( state );
}

void Frame::SetDeleteSelfOnClose( bool state )
{
	m_bDeleteSelfOnClose = state;
}

void Frame::OnDialogVariablesChanged( KeyValues *dialogVariables )
{
	StringIndex_t index = _title->GetUnlocalizedTextSymbol();
	if ( index != (StringIndex_t)-1 )
	{
		wchar_t buf[1024];
		localize()->ConstructString( buf, sizeof( buf ), index, dialogVariables );
		SetTitle( buf, true );
	}
}

void Frame::DoModal()
{
	MoveToCenterOfScreen();
	InvalidateLayout( false, false );
	Activate();
	m_hPreviousModal = input()->GetAppModalSurface();
	input()->SetAppModalSurface( GetVPanel() );
}

void Frame::CloseModal()
{
	input()->ReleaseAppModalSurface();
	if ( m_hPreviousModal )
	{
		input()->SetAppModalSurface( m_hPreviousModal );
		m_hPreviousModal = 0;
	}
	PostMessage( this, new KeyValues( "Close" ), 0.0f );
}
