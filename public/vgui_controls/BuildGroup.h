#ifndef VGUI_BUILDGROUP_H
#define VGUI_BUILDGROUP_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/VGUI.h"
#include "vgui/ISurface.h"
#include "vgui/MouseCode.h"
#include "vgui/KeyCode.h"
#include "vgui_controls/PHandle.h"
#include "UtlVector.h"
#include "utlsymbol.h"

class KeyValues;

namespace vgui2
{
	class Panel;
	class Label;
	class IScheme;

	class BuildGroup
	{
		friend class Panel;
	public:
		BuildGroup( Panel * arg1, Panel * arg2 );
		~BuildGroup(  );
		virtual void SetEnabled( bool arg1 );
		virtual bool IsEnabled(  );
		virtual Panel * GetCurrentPanel(  );
		virtual void LoadControlSettings( const char * arg1, const char * arg2 );
		void ReloadControlSettings(  );
		void ChangeControlSettingsFile( const char * arg1 );
		virtual bool SaveControlSettings(  );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual void RemoveSettings(  );
		void GetNewFieldName( char * arg1, Panel * arg2 );
		Panel * FieldNameTaken( const char * arg1 );
		Panel * NewControl( KeyValues * arg1, int arg2, int arg3 );
		Panel * NewControl( const char * arg1, int arg2, int arg3 );
		virtual void SetContextPanel( Panel * arg1 );
		virtual Panel * GetContextPanel(  );
		CUtlVector<vgui2::PHandle> * GetPanelList(  );
		virtual const char * GetResourceName()
		{
			return m_pResourceName;
		}
		virtual void PanelAdded( Panel * arg1 );
		virtual void MousePressed( MouseCode arg1, Panel * arg2 );
		virtual void MouseReleased( MouseCode arg1, Panel * arg2 );
		virtual CUtlVector<vgui2::PHandle> * GetControlGroup(  );
		virtual void ToggleRulerDisplay(  );
		virtual void SetRulerLabelsVisible( bool arg1 );
		virtual bool HasRulersOn(  );
		virtual void DrawRulers(  );
		void RegisterControlSettingsFile( const char * arg1, const char * arg2 );
		int GetRegisteredControlSettingsFileCount(  );
		const char * GetRegisteredControlSettingsFileByIndex( int arg1 );
		KeyValues * GetDialogVariables(  );
	protected:
		virtual void CursorMoved( int arg1, int arg2, Panel * arg3 );
		virtual void MouseDoublePressed( MouseCode arg1, Panel * arg2 );
		virtual void KeyCodeTyped( KeyCode arg1, Panel * arg2 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual HCursor GetCursor( Panel * arg1 );
	private:
		void ApplySnap( Panel * arg1 );
		Panel * CreateBuildDialog(  );
		void ActivateBuildDialog(  );
		void DeleteAllControlsCreatedByControlSettingsFile(  );

	private:
		bool _enabled;
		int _snapX;
		int _snapY;
		HCursor _cursor_sizenwse;
		HCursor _cursor_sizenesw;
		HCursor _cursor_sizewe;
		HCursor _cursor_sizens;
		HCursor _cursor_sizeall;
		bool _dragging;
		MouseCode _dragMouseCode;
		int _dragStartPanelPos[2];
		int _dragStartCursorPos[2];
		Panel * _currentPanel;
		CUtlVector<vgui2::PHandle> _panelDar;
		char * m_pResourceName;
		char * m_pResourcePathID;
		PHandle m_hBuildDialog;
		Panel * m_pBuildContext;
		Panel * m_pParentPanel;
		CUtlVector<vgui2::PHandle> _controlGroup;
		CUtlVector<int> _groupDeltaX;
		CUtlVector<int> _groupDeltaY;
		Label * _rulerNumber[4];
		bool _showRulers;
		CUtlVector<CUtlSymbol> m_RegisteredControlSettingsFiles;
	};
}

#endif // VGUI_BUILDGROUP_H
