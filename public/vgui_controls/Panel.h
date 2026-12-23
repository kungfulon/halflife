#ifndef VGUI_PANEL_H
#define VGUI_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "../../common/compiler.h"
#include "vgui/IClientPanel.h"
#include "vgui/IInput.h"
#include "vgui/IBorder.h"
#include "vgui/Dar.h"
#include "vgui/MessageMap.h"

namespace vgui2
{
	class BuildGroup;
	class Tooltip;
	class PHandle;

	template< class T >
	inline T *SETUP_PANEL( T *panel )
	{
		panel->MakeReadyForUse();
		return panel;
	}

	class Panel : public IClientPanel
	{
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "Panel" );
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
				map = FindOrAddPanelMessageMap( "Panel" );
				map->pfnClassName = GetPanelClassName;
				if ( map && GetPanelBaseClassName() )
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual inline PanelMessageMap *GetMessageMap();




		static const char *GetPanelClassName() { return "Panel"; }
		static const char *GetPanelBaseClassName() { return NULL; }
		class Panel_RegisterMap
		{
		public:
			Panel_RegisterMap() { Panel::ChainToMap(); }
		} m_RegisterClass;

		class PanelMessageFunc_Repaint
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Repaint", (MessageFunc_t)&Panel::Repaint, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_Repaint() { InitVar(); }
		} m_Repaint_register;

		enum PinCorner_e
		{
			PIN_TOPLEFT = 0,
			PIN_TOPRIGHT = 1,
			PIN_BOTTOMLEFT = 2,
			PIN_BOTTOMRIGHT = 3,
		};

		enum AutoResize_e
		{
			AUTORESIZE_NO = 0,
			AUTORESIZE_RIGHT = 1,
			AUTORESIZE_DOWN = 2,
			AUTORESIZE_DOWNANDRIGHT = 3,
		};

		class PanelMessageFunc_OnCommand
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Command", (MessageFunc_t)&Panel::OnCommand, 1,
						DATATYPE_CONSTCHARPTR, "command", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnCommand() { InitVar(); }
		} m_OnCommand_register;

		class PanelMessageFunc_OnMouseCaptureLost
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MouseCaptureLost", (MessageFunc_t)&Panel::OnMouseCaptureLost, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnMouseCaptureLost() { InitVar(); }
		} m_OnMouseCaptureLost_register;

		class PanelMessageFunc_OnSetFocus
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "SetFocus", (MessageFunc_t)&Panel::OnSetFocus, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnSetFocus() { InitVar(); }
		} m_OnSetFocus_register;

		class PanelMessageFunc_OnKillFocus
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KillFocus", (MessageFunc_t)&Panel::OnKillFocus, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnKillFocus() { InitVar(); }
		} m_OnKillFocus_register;

		class PanelMessageFunc_OnDelete
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Delete", (MessageFunc_t)&Panel::OnDelete, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnDelete() { InitVar(); }
		} m_OnDelete_register;

		class PanelMessageFunc_OnTick
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Tick", (MessageFunc_t)&Panel::OnTick, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnTick() { InitVar(); }
		} m_OnTick_register;

		class PanelMessageFunc_OnCursorMoved
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "OnCursorMoved", (MessageFunc_t)&Panel::OnCursorMoved, 2,
						DATATYPE_INT, "x", DATATYPE_INT, "y" );
				}

			}
			PanelMessageFunc_OnCursorMoved() { InitVar(); }
		} m_OnCursorMoved_register;

		class PanelMessageFunc_OnMouseFocusTicked
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "OnMouseFocusTicked", (MessageFunc_t)&Panel::OnMouseFocusTicked, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_OnMouseFocusTicked() { InitVar(); }
		} m_OnMouseFocusTicked_register;

		static PanelMap_t m_PanelMap;
		static MessageMapItem_t m_MessageMap[1];

	protected:
		class PanelMessageFunc_OnRequestFocus
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "OnRequestFocus", (MessageFunc_t)&Panel::OnRequestFocus, 2,
						DATATYPE_INT, "subFocus", DATATYPE_INT, "defaultPanel" );
				}

			}
			PanelMessageFunc_OnRequestFocus() { InitVar(); }
		} m_OnRequestFocus_register;

	private:
		class PanelMessageFunc_InternalCursorMoved
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "CursorMoved", (MessageFunc_t)&Panel::InternalCursorMoved, 2,
						DATATYPE_INT, "xpos", DATATYPE_INT, "ypos" );
				}

			}
			PanelMessageFunc_InternalCursorMoved() { InitVar(); }
		} m_InternalCursorMoved_register;

		class PanelMessageFunc_InternalCursorEntered
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "CursorEntered", (MessageFunc_t)&Panel::InternalCursorEntered, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalCursorEntered() { InitVar(); }
		} m_InternalCursorEntered_register;

		class PanelMessageFunc_InternalCursorExited
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "CursorExited", (MessageFunc_t)&Panel::InternalCursorExited, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalCursorExited() { InitVar(); }
		} m_InternalCursorExited_register;

		class PanelMessageFunc_InternalMousePressed
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MousePressed", (MessageFunc_t)&Panel::InternalMousePressed, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMousePressed() { InitVar(); }
		} m_InternalMousePressed_register;

		class PanelMessageFunc_InternalMouseDoublePressed
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MouseDoublePressed", (MessageFunc_t)&Panel::InternalMouseDoublePressed, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMouseDoublePressed() { InitVar(); }
		} m_InternalMouseDoublePressed_register;

		class PanelMessageFunc_InternalMouseReleased
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MouseReleased", (MessageFunc_t)&Panel::InternalMouseReleased, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMouseReleased() { InitVar(); }
		} m_InternalMouseReleased_register;

		class PanelMessageFunc_InternalMouseWheeled
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MouseWheeled", (MessageFunc_t)&Panel::InternalMouseWheeled, 1,
						DATATYPE_INT, "delta", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMouseWheeled() { InitVar(); }
		} m_InternalMouseWheeled_register;

		class PanelMessageFunc_InternalKeyCodePressed
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KeyCodePressed", (MessageFunc_t)&Panel::InternalKeyCodePressed, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalKeyCodePressed() { InitVar(); }
		} m_InternalKeyCodePressed_register;

		class PanelMessageFunc_InternalKeyCodeTyped
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KeyCodeTyped", (MessageFunc_t)&Panel::InternalKeyCodeTyped, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalKeyCodeTyped() { InitVar(); }
		} m_InternalKeyCodeTyped_register;

		class PanelMessageFunc_InternalKeyTyped
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KeyTyped", (MessageFunc_t)&Panel::InternalKeyTyped, 1,
						DATATYPE_INT, "unichar", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalKeyTyped() { InitVar(); }
		} m_InternalKeyTyped_register;

		class PanelMessageFunc_InternalKeyCodeReleased
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KeyCodeReleased", (MessageFunc_t)&Panel::InternalKeyCodeReleased, 1,
						DATATYPE_INT, "code", DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalKeyCodeReleased() { InitVar(); }
		} m_InternalKeyCodeReleased_register;

		class PanelMessageFunc_InternalKeyFocusTicked
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "KeyFocusTicked", (MessageFunc_t)&Panel::InternalKeyFocusTicked, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalKeyFocusTicked() { InitVar(); }
		} m_InternalKeyFocusTicked_register;

		class PanelMessageFunc_InternalMouseFocusTicked
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "MouseFocusTicked", (MessageFunc_t)&Panel::InternalMouseFocusTicked, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMouseFocusTicked() { InitVar(); }
		} m_InternalMouseFocusTicked_register;

		class PanelMessageFunc_InternalInvalidateLayout
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Invalidate", (MessageFunc_t)&Panel::InternalInvalidateLayout, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalInvalidateLayout() { InitVar(); }
		} m_InternalInvalidateLayout_register;

		class PanelMessageFunc_InternalMove
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					Panel::AddToMap( "Move", (MessageFunc_t)&Panel::InternalMove, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}

			}
			PanelMessageFunc_InternalMove() { InitVar(); }
		} m_InternalMove_register;

	private:
		enum
		{
			BUILDMODE_EDITABLE = 1,
			BUILDMODE_DELETABLE = 2,
			BUILDMODE_SAVE_XPOS_RIGHTALIGNED = 4,
			BUILDMODE_SAVE_XPOS_CENTERALIGNED = 8,
			BUILDMODE_SAVE_YPOS_BOTTOMALIGNED = 16,
			BUILDMODE_SAVE_YPOS_CENTERALIGNED = 32,
		};

	public:
		enum eHDProportionalStyle
		{
			HD_PROPORTIONAL_USE_PARENT = 0,
			HD_PROPORTIONAL_FORCE_DISABLED = 1,
			HD_PROPORTIONAL_ENABLED = 2,
		};

	public:
		Panel();
		Panel( Panel * parent );
		Panel( Panel * parent, const char * panelName );
		Panel( Panel * parent, const char * panelName, HScheme scheme );
		virtual ~Panel();
		virtual VPANEL GetVPanel() { return _vpanel; }
		void SetName( const char * panelName );
		virtual const char * GetName();
		virtual const char * GetClassName();
		void MakeReadyForUse();
		void SetPos( int x, int y );
		void GetPos( int & x, int & y );
		void SetSize( int wide, int tall );
		void GetSize( int & wide, int & tall );
		void SetBounds( int x, int y, int wide, int tall );
		void GetBounds( int & x, int & y, int & wide, int & tall );
		int GetWide();
		void SetWide( int wide );
		int GetTall();
		void SetTall( int tall );
		void SetMinimumSize( int wide, int tall );
		void GetMinimumSize( int & wide, int & tall );
		bool IsBuildModeEditable();
		void SetBuildModeEditable( bool state );
		bool IsBuildModeDeletable();
		void SetBuildModeDeletable( bool state );
		bool IsBuildModeActive();
		void SetZPos( int z );
		virtual void SetVisible( bool state );
		virtual bool IsVisible();
		virtual VPANEL IsWithinTraverse( int x, int y, bool traversePopups );
		virtual void Repaint();
		virtual void PostMessage( VPANEL target, KeyValues * message, float delaySeconds );
		bool IsWithin( int x, int y );
		void LocalToScreen( int & x, int & y );
		void ScreenToLocal( int & x, int & y );
		void ParentLocalToScreen( int & x, int & y );
		void MakePopup( bool showTaskbarIcon, bool disabled );
		virtual void OnMove();
		virtual Panel * GetParent();
		virtual VPANEL GetVParent();
		virtual void SetParent( Panel * newParent );
		virtual void SetParent( VPANEL newParent );
		virtual bool HasParent( VPANEL potentialParent );
		int GetChildCount();
		Panel * GetChild( int index );
		Panel * FindChildByName( const char * childName, bool recurseDown );
		Panel * FindSiblingByName( const char * siblingName );
		void CallParentFunction( KeyValues * message );
		virtual void SetAutoDelete( bool state );
		virtual bool IsAutoDeleteSet();
		virtual void DeletePanel();
		virtual void AddActionSignalTarget( Panel * messageTarget );
		virtual void AddActionSignalTarget( VPANEL messageTarget );
		virtual void RemoveActionSignalTarget( Panel * oldTarget );
		virtual void PostActionSignal( KeyValues * message );
		virtual bool RequestInfoFromChild( const char * childName, KeyValues * outputData );
		virtual void PostMessageToChild( const char * childName, KeyValues * message );
		virtual void PostMessage( Panel * target, KeyValues * message, float delay );
		virtual bool RequestInfo( KeyValues * outputData );
		virtual bool SetInfo( KeyValues * inputData );
		virtual void SetEnabled( bool state );
		virtual bool IsEnabled();
		virtual bool IsPopup();
		virtual void GetClipRect( int & x0, int & y0, int & x1, int & y1 );
		virtual void MoveToFront();
		void SetPinCorner( PinCorner_e pinCorner );
		PinCorner_e GetPinCorner();
		void SetAutoResize( AutoResize_e resizeDir );
		AutoResize_e GetAutoResize();
		virtual void SetBgColor( Color color );
		virtual void SetFgColor( Color color );
		virtual Color GetBgColor();
		virtual Color GetFgColor();
		virtual void SetCursor( HCursor cursor );
		virtual HCursor GetCursor();
		virtual void RequestFocus( int direction );
		virtual bool HasFocus();
		virtual void InvalidateLayout( bool layoutNow, bool reloadScheme );
		virtual bool RequestFocusPrev( VPANEL panel );
		virtual bool RequestFocusNext( VPANEL panel );
		virtual void SetTabPosition( int position );
		virtual int GetTabPosition();
		virtual void SetBorder( IBorder * border );
		virtual IBorder * GetBorder();
		virtual void SetPaintBorderEnabled( bool state );
		virtual void SetPaintBackgroundEnabled( bool state );
		virtual void SetPaintEnabled( bool state );
		virtual void SetPostChildPaintEnabled( bool state );
		virtual void GetInset( int & left, int & top, int & right, int & bottom );
		virtual void GetPaintSize( int & wide, int & tall );
		virtual void SetBuildGroup( BuildGroup * buildGroup );
		virtual bool IsBuildGroupEnabled();
		virtual bool IsCursorNone();
		virtual bool IsCursorOver();
		virtual void MarkForDeletion();
		virtual bool IsLayoutInvalid();
		virtual Panel * HasHotkey( wchar_t key );
		virtual bool IsOpaque();
		virtual HScheme GetScheme();
		virtual void SetScheme( const char * tag );
		virtual void SetScheme( HScheme scheme );
		virtual Color GetSchemeColor( const char * keyName, IScheme * pScheme );
		virtual Color GetSchemeColor( const char * keyName, Color defaultColor, IScheme * pScheme );
		virtual void ApplySchemeSettings( IScheme * pScheme );
		virtual void ApplySettings( KeyValues * inResourceData );
		virtual void GetSettings( KeyValues * outResourceData );
		virtual const char * GetDescription();
		virtual const char * GetModuleName();
		virtual void ApplyUserConfigSettings( KeyValues * arg1 );
		virtual void GetUserConfigSettings( KeyValues * userConfig );
		virtual bool HasUserConfigSettings();
		virtual void OnThink();
		virtual void OnChildAdded( VPANEL arg1 );
		virtual void OnSizeChanged( int newWide, int newTall );
		virtual void OnMessage( const KeyValues * params, VPANEL ifromPanel );
		virtual void OnCommand( const char * arg1 );
		virtual void OnMouseCaptureLost();
		virtual void OnSetFocus();
		virtual void OnKillFocus();
		virtual void OnDelete();
		virtual void OnTick();
		virtual void OnCursorMoved( int x, int y );
		virtual void OnCursorEntered();
		virtual void OnCursorExited();
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnMouseReleased( MouseCode code );
		virtual void OnMouseWheeled( int delta );
		virtual void OnKeyCodePressed( KeyCode code );
		virtual void OnKeyCodeTyped( KeyCode code );
		virtual void OnKeyTyped( wchar_t unichar );
		virtual void OnKeyCodeReleased( KeyCode code );
		virtual void OnKeyFocusTicked();
		virtual void OnMouseFocusTicked();
		virtual void PaintBackground();
		virtual void Paint();
		virtual void PaintBorder();
		virtual void PaintBuildOverlay();
		virtual void PostChildPaint();
		virtual void PerformLayout();
		virtual PanelMap_t * GetPanelMap();
		virtual VPANEL GetCurrentKeyFocus();
		Tooltip * GetTooltip();
		virtual bool IsProportional();
		virtual void SetProportional( bool state );
		int GetProportionalScaledValue( int value );
		int GetProportionalNormalizedValue( int value );
		void GetProportionalBase( int & width, int & height );
		virtual void SetMouseInputEnabled( bool state );
		virtual void SetKeyBoardInputEnabled( bool state );
		virtual bool IsMouseInputEnabled();
		virtual bool IsKeyBoardInputEnabled();
	protected:
		virtual void OnRequestFocus( VPANEL subFocus, VPANEL defaultPanel );
		virtual void * QueryInterface( EInterfaceID id );
	private:
		virtual Panel * GetPanel() { return this; }
		virtual void Think();
		virtual void PerformApplySchemeSettings();
		void InternalPerformLayout();
		void InternalSetCursor();
		virtual void InternalCursorMoved( int x, int y );
		virtual void InternalCursorEntered();
		virtual void InternalCursorExited();
		virtual void InternalMousePressed( int code );
		virtual void InternalMouseDoublePressed( int code );
		virtual void InternalMouseReleased( int code );
		virtual void InternalMouseWheeled( int delta );
		virtual void InternalKeyCodePressed( int code );
		virtual void InternalKeyCodeTyped( int code );
		virtual void InternalKeyTyped( int unichar );
		virtual void InternalKeyCodeReleased( int code );
		virtual void InternalKeyFocusTicked();
		virtual void InternalMouseFocusTicked();
		virtual void InternalInvalidateLayout();
		virtual void InternalMove();
		virtual void InternalFocusChanged( bool lost );
		virtual void PaintTraverse( bool repaint, bool allowForce );
		void Init( int x, int y, int wide, int tall );
		void PreparePanelMap( PanelMap_t * panelMap );
		void OnOldMessage( KeyValues * params, VPANEL ifromPanel );
	public:
		bool IsHDProportional();
		void SetHDProportional( bool bIsProportional );
		void SetHDProportional( eHDProportionalStyle eStyle );

	private:
		VPANEL _vpanel;
		HCursor _cursor;
		bool _markedForDeletion;
		IBorder * _border;
		bool _needsRepaint;
		BuildGroup * _buildGroup;
		Color _fgColor;
		Color _bgColor;
		bool _paintBorderEnabled;
		bool _paintBackgroundEnabled;
		bool _paintEnabled;
		bool _postChildPaintEnabled;
		char * _panelName;
		bool _needsLayout;
		bool _needsSchemeUpdate;
		bool _autoDelete;
		int _tabPosition;
		Dar<HPanel> _actionSignalTargetDar;
		PinCorner_e _pinCorner;
		AutoResize_e _autoResizeDirection;
		unsigned int m_iScheme;
		unsigned char _buildModeFlags;
		bool m_bProportional;
		bool m_bInPerformLayout;
		Tooltip * m_pTooltips;
		eHDProportionalStyle m_eIsHDProportional = HD_PROPORTIONAL_USE_PARENT;
	};


}

#ifndef VGUI_PANEL_DEFER_MESSAGE_MAP_BODY
#include "vgui_controls/PanelMessageMapInline.h"
#endif

#endif // VGUI_PANEL_H
