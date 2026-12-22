#ifndef VGUI_EDITABLEPANEL_H
#define VGUI_EDITABLEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui_controls/FocusNavGroup.h"

namespace vgui2
{
	class Panel;
	class BuildGroup;
	class TextImage;
	class IImage;
	class Menu;
	class Button;
	class Label;
	class FrameButton;
	class FrameSystemButton;

	class EditablePanel : public Panel
	{
	public:
		class EditablePanel_RegisterMap
		{
		public:
			EditablePanel_RegisterMap() { EditablePanel::ChainToMap(); }
		};
	protected:
		class PanelMessageFunc_OnDefaultButtonSet
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnDefaultButtonSet() { InitVar(); }
		};
		class PanelMessageFunc_OnCurrentDefaultButtonSet
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnCurrentDefaultButtonSet() { InitVar(); }
		};
		class PanelMessageFunc_OnFindDefaultButton
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnFindDefaultButton() { InitVar(); }
		};
	public:
		EditablePanel_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnDefaultButtonSet m_OnDefaultButtonSet_register;
		PanelMessageFunc_OnCurrentDefaultButtonSet m_OnCurrentDefaultButtonSet_register;
		PanelMessageFunc_OnFindDefaultButton m_OnFindDefaultButton_register;
	private:
		BuildGroup * _buildGroup;
		FocusNavGroup m_NavGroup;
		KeyValues * m_pDialogVariables;
		int _baseWide;
		int _baseTall;
		char * m_pszConfigName;
		int m_iConfigID;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "EditablePanel" );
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
				map = FindOrAddPanelMessageMap( "EditablePanel" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "EditablePanel"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		EditablePanel( Panel * arg1, const char * arg2 );
		EditablePanel( Panel * arg1, const char * arg2, HScheme arg3 );
		virtual ~EditablePanel(  );
		virtual void LoadControlSettings( const char * arg1, const char * arg2 );
		virtual void LoadUserConfig( const char * arg1, int arg2 );
		virtual void SaveUserConfig(  );
		virtual void LoadControlSettingsAndUserConfig( const char * arg1, int arg2 );
		virtual void ActivateBuildMode(  );
		virtual BuildGroup * GetBuildGroup(  );
		virtual Panel * CreateControlByName( const char * arg1 );
		virtual void SetControlString( const char * arg1, const char * arg2 );
		virtual void SetControlInt( const char * arg1, int arg2 );
		virtual int GetControlInt( const char * arg1, int arg2 );
		virtual const char * GetControlString( const char * arg1, const char * arg2 );
		virtual void GetControlString( const char * arg1, char * arg2, int arg3, const char * arg4 );
		virtual void SetControlEnabled( const char * arg1, bool arg2 );
		virtual void SetControlVisible( const char * arg1, bool arg2 );
		virtual void SetDialogVariable( const char * arg1, const char * arg2 );
		virtual void SetDialogVariable( const char * arg1, const wchar_t * arg2 );
		virtual void SetDialogVariable( const char * arg1, int arg2 );
		virtual void SetDialogVariable( const char * arg1, float arg2 );
		virtual void RequestFocus( int arg1 );
		virtual bool RequestFocusNext( VPANEL arg1 );
		virtual bool RequestFocusPrev( VPANEL arg1 );
		virtual void OnSetFocus(  );
		virtual void OnRequestFocus( VPANEL arg1, VPANEL arg2 );
		virtual VPANEL GetCurrentKeyFocus(  );
		virtual Panel * HasHotkey( wchar_t arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual bool RequestInfo( KeyValues * arg1 );
		virtual void RegisterControlSettingsFile( const char * arg1, const char * arg2 );
		KeyValues * GetDialogVariables(  );
	protected:
		virtual void PaintBackground(  );
		virtual FocusNavGroup & GetFocusNavGroup(  );
		virtual void OnDefaultButtonSet( Panel * arg1 );
		virtual void OnCurrentDefaultButtonSet( Panel * arg1 );
		virtual void OnFindDefaultButton(  );
		virtual void OnChildAdded( VPANEL arg1 );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void OnClose(  );
		virtual void ApplyUserConfigSettings( KeyValues * arg1 );
		virtual void GetUserConfigSettings( KeyValues * arg1 );
	private:
		void ForceSubPanelsToUpdateWithNewDialogVariables(  );
	};
	inline void EditablePanel::PanelMessageFunc_OnDefaultButtonSet::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			EditablePanel::AddToMap( "DefaultButtonSet", (MessageFunc_t)&EditablePanel::OnDefaultButtonSet, 1,
				DATATYPE_PTR, "button", DATATYPE_VOID, NULL );
		}

	}
	inline void EditablePanel::PanelMessageFunc_OnCurrentDefaultButtonSet::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			EditablePanel::AddToMap( "CurrentDefaultButtonSet", (MessageFunc_t)&EditablePanel::OnCurrentDefaultButtonSet, 1,
				DATATYPE_PTR, "button", DATATYPE_VOID, NULL );
		}

	}
	inline void EditablePanel::PanelMessageFunc_OnFindDefaultButton::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			EditablePanel::AddToMap( "FindDefaultButton", (MessageFunc_t)&EditablePanel::OnFindDefaultButton, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}

}

#endif // VGUI_EDITABLEPANEL_H
